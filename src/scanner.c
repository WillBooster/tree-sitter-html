// code-gauge-allow-file fileNcss -- The external scanner state machines form one cohesive module; splitting unrelated routines would only relocate this size.
#include "tag.h"
#include "tree_sitter/parser.h"
#include "characterReference.h"

enum TokenType {
    START_TAG_NAME,
    SCRIPT_START_TAG_NAME,
    STYLE_START_TAG_NAME,
    END_TAG_NAME,
    ERRONEOUS_END_TAG_NAME,
    SELF_CLOSING_TAG_DELIMITER,
    IMPLICIT_END_TAG,
    RAW_TEXT,
    COMMENT,
    PROCESSING_INSTRUCTION,
    ELEMENT_TEXT,
    ATTRIBUTE_ENTITY,
    UNQUOTED_ATTRIBUTE_ENTITY,
    ATTRIBUTE_FRAGMENT,
    VOID_START_TAG_NAME,
    TEXT_ENTITY,
    EMPTY_ATTRIBUTE_VALUE,
    END_TAG_CLOSE,
};

typedef struct {
    Tag tag;
    uint32_t parent;
    uint32_t names;
} TagFrame;

typedef struct {
    uint64_t hash;
    uint32_t children[2];
    uint32_t frame;
    uint8_t bit;
} NameNode;

typedef struct {
    Array(NameNode) names;
    Array(TagFrame) frames;
    uint32_t recent_frames[64][2];
    uint32_t current;
    uint32_t closing_position;
    uint32_t closing_next;
    uint32_t closing_target;
} Scanner;

static bool scan_contiguous_attribute_content(TSLexer *lexer, const bool *valid_symbols);
static bool scan_unquoted_attribute_fragment(TSLexer *lexer);
static bool is_unquoted_attribute_content(int32_t character);
static bool is_attribute_whitespace(int32_t character);

static inline void advance(TSLexer *lexer) { lexer->advance(lexer, false); }

static inline void skip(TSLexer *lexer) { lexer->advance(lexer, true); }

static inline Tag *top_tag(Scanner *scanner) {
    return scanner->current == 0 ? NULL : &scanner->frames.contents[scanner->current - 1].tag;
}

static uint64_t name_hash(const Tag *tag);
static uint32_t insert_name(Scanner *scanner, uint32_t root, const Tag *tag, uint64_t hash);

static void push_tag(Scanner *scanner, Tag tag) {
    uint64_t hash = name_hash(&tag);
    uint32_t slot = (scanner->current * 31u + (uint32_t)hash) % 64;
    uint32_t *recent = scanner->recent_frames[slot];
    for (unsigned i = 0; i < 2 && recent[i]; i++) {
        const TagFrame *frame = &scanner->frames.contents[recent[i] - 1];
        if (frame->parent == scanner->current && frame->tag.type == tag.type && tag_eq(&frame->tag, &tag)) {
            tag_free(&tag);
            scanner->current = recent[i];
            return;
        }
    }
    uint32_t names = scanner->current == 0 ? 0 : scanner->frames.contents[scanner->current - 1].names;
    TagFrame frame = {tag, scanner->current, insert_name(scanner, names, &tag, hash)};
    array_push(&scanner->frames, frame);
    scanner->current = scanner->frames.size;
    recent[1] = recent[0];
    recent[0] = scanner->current;
}

static void pop_tag(Scanner *scanner) {
    scanner->current = scanner->frames.contents[scanner->current - 1].parent;
}

// The runtime creates a scanner for each parse and destroys it on reset. Immutable frames keep snapshots
// valid across parse branches without copying or truncating the open tags into the fixed-size serialization buffer.
static unsigned serialize(Scanner *scanner, char *buffer) {
    memcpy(buffer, &scanner->current, sizeof(scanner->current));
    return sizeof(scanner->current);
}

static void deserialize(Scanner *scanner, const char *buffer, unsigned length) {
    scanner->current = 0;
    if (length == sizeof(scanner->current)) {
        memcpy(&scanner->current, buffer, sizeof(scanner->current));
        assert(scanner->current <= scanner->frames.size);
    }
}

static unsigned hash_bit(uint64_t hash, uint8_t bit);
static bool name_matches(const Scanner *scanner, uint32_t leaf, const Tag *tag);

// code-gauge-allow functionNcss -- Trie insertion finds its split, preserves collisions and copies one ancestor path; splitting these phases would only move the shared path bookkeeping.
static uint32_t insert_name(Scanner *scanner, uint32_t root, const Tag *tag, uint64_t hash) {
    uint32_t path[64];
    unsigned depth = 0;
    uint32_t current = root;
    while (current && !scanner->names.contents[current - 1].frame) {
        const NameNode *node = &scanner->names.contents[current - 1];
        path[depth++] = current;
        current = node->children[hash_bit(hash, node->bit)];
    }
    uint32_t collision = 0;
    if (current && scanner->names.contents[current - 1].hash == hash) {
        collision = current;
        if (name_matches(scanner, current, tag)) return root;
    }
    NameNode leaf = {hash, {collision, 0}, scanner->frames.size + 1, 0};
    array_push(&scanner->names, leaf);
    uint32_t inserted = scanner->names.size;
    if (current && !collision) {
        uint8_t bit = 0;
        uint64_t difference = hash ^ scanner->names.contents[current - 1].hash;
        while (!(difference & (UINT64_C(1) << bit))) bit++;
        while (depth && scanner->names.contents[path[depth - 1] - 1].bit > bit) current = path[--depth];
        NameNode branch = {0, {0, 0}, 0, bit};
        branch.children[hash_bit(hash, bit)] = inserted;
        branch.children[!hash_bit(hash, bit)] = current;
        array_push(&scanner->names, branch);
        inserted = scanner->names.size;
    }
    while (depth) {
        NameNode node = scanner->names.contents[path[--depth] - 1];
        node.children[hash_bit(hash, node.bit)] = inserted;
        array_push(&scanner->names, node);
        inserted = scanner->names.size;
    }
    return inserted;
}

static bool has_open_tag(const Scanner *scanner, const Tag *tag) {
    uint64_t hash = name_hash(tag);
    uint32_t current = scanner->current == 0 ? 0 : scanner->frames.contents[scanner->current - 1].names;
    while (current && !scanner->names.contents[current - 1].frame) {
        const NameNode *node = &scanner->names.contents[current - 1];
        current = node->children[hash_bit(hash, node->bit)];
    }
    if (!current || scanner->names.contents[current - 1].hash != hash) return false;
    return name_matches(scanner, current, tag);
}

static bool name_matches(const Scanner *scanner, uint32_t leaf, const Tag *tag) {
    for (; leaf; leaf = scanner->names.contents[leaf - 1].children[0]) {
        const Tag *candidate = &scanner->frames.contents[scanner->names.contents[leaf - 1].frame - 1].tag;
        if (tag_eq(candidate, tag)) return true;
    }
    return false;
}

static uint64_t name_hash(const Tag *tag) {
    uint64_t hash = (UINT64_C(14695981039346656037) ^ tag->type) * UINT64_C(1099511628211);
    if (tag->type == CUSTOM) {
        unsigned size = 0;
        const char *contents = tag_custom_name(tag, &size);
        for (unsigned i = 0; i < size; i++) {
            hash = (hash ^ (uint8_t)contents[i]) * UINT64_C(1099511628211);
        }
    }
    return hash;
}

static unsigned hash_bit(uint64_t hash, uint8_t bit) {
    return (hash >> bit) & 1;
}

static void scan_comment(TSLexer *lexer, bool delimited) {
    // The opening dashes count toward `-->`, so `<!-->` is a complete comment, but not toward `--!>`.
    unsigned dashes = 2;
    unsigned bang_dashes = 4;
    bool bang = false;
    while (!at_eof(lexer) && (lexer->lookahead != '>' || (delimited && dashes < 2 && !bang))) {
        if (lexer->lookahead == '-') {
            dashes++;
            bang = false;
        } else {
            bang = lexer->lookahead == '!' && dashes >= bang_dashes;
            dashes = 0;
            bang_dashes = 2;
        }
        advance(lexer);
    }
    advance(lexer);
    lexer->mark_end(lexer);
    lexer->result_symbol = COMMENT;
}

static bool is_raw_name_boundary(TSLexer *lexer);
static bool scan_processing_instruction_target(TSLexer *lexer);
typedef enum { ELEMENT_TEXT_NONE, ELEMENT_TEXT_RAW, ELEMENT_TEXT_RCDATA, ELEMENT_TEXT_PLAINTEXT } ElementTextMode;

static ElementTextMode element_text_mode(Scanner *scanner);
static ElementTextMode classify_element_text(const Tag *tag);

static bool scan_processing_instruction(TSLexer *lexer, const bool *valid_symbols) {
    if (!valid_symbols[PROCESSING_INSTRUCTION]) {
        return false;
    }
    advance(lexer);
    if (at_eof(lexer)) {
        return false;
    }
    bool valid = scan_processing_instruction_target(lexer);
    while (!at_eof(lexer) && lexer->lookahead != '>') {
        advance(lexer);
    }
    advance(lexer);
    lexer->mark_end(lexer);
    lexer->result_symbol = valid ? PROCESSING_INSTRUCTION : COMMENT;
    return true;
}

static ElementTextMode element_text_mode(Scanner *scanner) {
    const Tag *tag = top_tag(scanner);
    return tag ? classify_element_text(tag) : ELEMENT_TEXT_NONE;
}

static ElementTextMode classify_element_text(const Tag *tag) {
    if (tag->type == TEXTAREA || tag->type == TITLE) return ELEMENT_TEXT_RCDATA;
    if (tag->type == IFRAME) return ELEMENT_TEXT_RAW;
    if (tag->type != CUSTOM) return ELEMENT_TEXT_NONE;
    if (TAG_CUSTOM_EQ(tag, "XMP") || TAG_CUSTOM_EQ(tag, "NOEMBED") || TAG_CUSTOM_EQ(tag, "NOFRAMES")) {
        return ELEMENT_TEXT_RAW;
    }
    return TAG_CUSTOM_EQ(tag, "PLAINTEXT") ? ELEMENT_TEXT_PLAINTEXT : ELEMENT_TEXT_NONE;
}

static bool scan_processing_instruction_target(TSLexer *lexer) {
    char target[15];
    unsigned length = 0;
    int32_t first = ascii_upper(lexer->lookahead);
    bool valid = (first >= 'A' && first <= 'Z') || first == '_';
    while (!at_eof(lexer) && lexer->lookahead != '>' && lexer->lookahead != '?' &&
           !is_html_whitespace(lexer->lookahead)) {
        int32_t character = ascii_upper(lexer->lookahead);
        valid &= (character >= 'A' && character <= 'Z') ||
                 (character >= '0' && character <= '9') || character == '-' || character == '_';
        if (length < sizeof(target)) {
            target[length++] = (char)character;
        }
        advance(lexer);
    }
    return valid && (at_eof(lexer) ||
                     (!SLICE_EQ_LITERAL(target, length, "XML") &&
                      !SLICE_EQ_LITERAL(target, length, "XML-STYLESHEET")));
}

static inline bool at_element_text_stop(TSLexer *lexer, ElementTextMode mode);
static void advance_element_text_run(TSLexer *lexer, ElementTextMode mode);
static bool scan_element_end(TSLexer *lexer, const Tag *tag);
static bool scan_raw_name(TSLexer *lexer, const char *name, unsigned length);

static bool scan_element_text(Scanner *scanner, TSLexer *lexer, ElementTextMode mode) {
    const Tag *tag = top_tag(scanner);
    bool consumed = false;
    while (!at_element_text_stop(lexer, mode)) {
        if (lexer->lookahead == '<' && mode != ELEMENT_TEXT_PLAINTEXT) {
            lexer->mark_end(lexer);
            if (scan_element_end(lexer, tag)) {
                lexer->result_symbol = ELEMENT_TEXT;
                return consumed;
            }
        } else {
            advance_element_text_run(lexer, mode);
        }
        consumed = true;
    }
    if (consumed) {
        lexer->mark_end(lexer);
        lexer->result_symbol = ELEMENT_TEXT;
    }
    return consumed;
}

static inline bool at_element_text_stop(TSLexer *lexer, ElementTextMode mode) {
    return (mode == ELEMENT_TEXT_RCDATA && lexer->lookahead == '&') || at_eof(lexer);
}

static void advance_element_text_run(TSLexer *lexer, ElementTextMode mode) {
    if (mode == ELEMENT_TEXT_PLAINTEXT) {
        do {
            advance(lexer);
        } while (lexer->lookahead != 0);
    } else if (mode == ELEMENT_TEXT_RCDATA) {
        do {
            advance(lexer);
        } while (lexer->lookahead != 0 && lexer->lookahead != '<' && lexer->lookahead != '&');
    } else {
        do {
            advance(lexer);
        } while (lexer->lookahead != 0 && lexer->lookahead != '<');
    }
}

static bool scan_element_end(TSLexer *lexer, const Tag *tag) {
    advance(lexer);
    if (lexer->lookahead != '/') return false;
    advance(lexer);
    unsigned length = 0;
    const char *name = tag_raw_end_name(tag, &length);
    return scan_raw_name(lexer, name, length) && (is_raw_name_boundary(lexer) || at_eof(lexer));
}

typedef enum { RAW_TEXT_NORMAL, RAW_TEXT_ESCAPED, RAW_TEXT_DOUBLE_ESCAPED } RawTextMode;

static void advance_raw_normal(TSLexer *lexer);
static unsigned advance_raw_escaped(TSLexer *lexer, RawTextMode *mode, unsigned dashes);
static bool scan_raw_less_than(TSLexer *lexer, bool script, RawTextMode *mode);

static bool scan_raw_text(Scanner *scanner, TSLexer *lexer) {
    if (scanner->current == 0) {
        return false;
    }

    bool script = top_tag(scanner)->type == SCRIPT;
    RawTextMode mode = RAW_TEXT_NORMAL;
    unsigned dashes = 0;

    while (!at_eof(lexer)) {
        if (lexer->lookahead == '<') {
            lexer->mark_end(lexer);
            dashes = 0;
            RawTextMode previous_mode = mode;
            if (scan_raw_less_than(lexer, script, &mode)) {
                lexer->result_symbol = RAW_TEXT;
                return true;
            }
            if (previous_mode == RAW_TEXT_NORMAL && mode == RAW_TEXT_ESCAPED) {
                dashes = 2;
            }
            continue;
        }
        if (mode == RAW_TEXT_NORMAL) {
            advance_raw_normal(lexer);
            continue;
        }
        dashes = advance_raw_escaped(lexer, &mode, dashes);
    }

    lexer->mark_end(lexer);
    lexer->result_symbol = RAW_TEXT;
    return true;
}

static void advance_raw_normal(TSLexer *lexer) {
    do {
        advance(lexer);
    } while (lexer->lookahead != 0 && lexer->lookahead != '<');
}

static unsigned advance_raw_escaped(TSLexer *lexer, RawTextMode *mode, unsigned dashes) {
    if (lexer->lookahead == '-') {
        advance(lexer);
        return dashes + (dashes < 2);
    }
    if (lexer->lookahead == '>' && dashes == 2) {
        *mode = RAW_TEXT_NORMAL;
    }
    advance(lexer);
    return 0;
}

static bool scan_raw_less_than(TSLexer *lexer, bool script, RawTextMode *mode) {
    advance(lexer);
    if (lexer->lookahead == '/') {
        advance(lexer);
        bool matched = script ? scan_raw_name(lexer, "SCRIPT", 6) : scan_raw_name(lexer, "STYLE", 5);
        if (!matched || !(is_raw_name_boundary(lexer) || at_eof(lexer))) {
            return false;
        }
        if (*mode != RAW_TEXT_DOUBLE_ESCAPED) {
            return true;
        }
        *mode = RAW_TEXT_ESCAPED;
        return false;
    }
    if (script && *mode == RAW_TEXT_NORMAL && lexer->lookahead == '!') {
        advance(lexer);
        if (scan_raw_name(lexer, "--", 2)) {
            *mode = RAW_TEXT_ESCAPED;
        }
    } else if (*mode == RAW_TEXT_ESCAPED && scan_raw_name(lexer, "SCRIPT", 6) && is_raw_name_boundary(lexer)) {
        *mode = RAW_TEXT_DOUBLE_ESCAPED;
    }
    return false;
}

static bool scan_raw_name(TSLexer *lexer, const char *name, unsigned length) {
    for (unsigned i = 0; i < length; i++) {
        if (ascii_upper(lexer->lookahead) != name[i]) {
            return false;
        }
        advance(lexer);
    }
    return true;
}

static bool is_raw_name_boundary(TSLexer *lexer) {
    return lexer->lookahead == '>' || lexer->lookahead == '/' || is_html_whitespace(lexer->lookahead);
}

static bool can_implicitly_close(const Scanner *scanner, const TSLexer *lexer);

// code-gauge-allow functionCognitiveComplexity -- One lookahead decides optional ends and queued ancestor closes; extracting branches only relocates these decisions.
// code-gauge-allow functionNcss -- These decisions share the scanned next tag and its ownership.
static bool scan_implicit_end_tag(Scanner *scanner, TSLexer *lexer) {
    TSLexerPosition position;
    lexer->get_position(lexer, &position);
    if (lexer->lookahead == '/' && scanner->current && scanner->closing_target &&
        scanner->closing_position == position.bytes && scanner->current == scanner->closing_next &&
        scanner->current != scanner->closing_target) {
        pop_tag(scanner);
        scanner->closing_next = scanner->current;
        lexer->result_symbol = IMPLICIT_END_TAG;
        return true;
    }
    if (!can_implicitly_close(scanner, lexer)) {
        return false;
    }
    Tag *parent = top_tag(scanner);

    bool is_closing_tag = false;
    if (lexer->lookahead == '/') {
        is_closing_tag = true;
        advance(lexer);
    }

    Tag next_tag;
    if (!scan_tag(lexer, &next_tag)) {
        return false;
    }

    bool implicit = false;
    if (is_closing_tag) {
        if (!tag_eq(parent, &next_tag)) {
            implicit = has_open_tag(scanner, &next_tag);
            if (implicit) {
                uint32_t target = scanner->current;
                while (!tag_eq(&scanner->frames.contents[target - 1].tag, &next_tag)) {
                    target = scanner->frames.contents[target - 1].parent;
                }
                scanner->closing_position = position.bytes;
                scanner->closing_next = scanner->frames.contents[scanner->current - 1].parent;
                scanner->closing_target = target;
            }
        }
    } else {
        implicit = !tag_can_contain(parent, &next_tag);
    }
    tag_free(&next_tag);
    if (implicit) {
        pop_tag(scanner);
        lexer->result_symbol = IMPLICIT_END_TAG;
    }
    return implicit;
}

static bool can_implicitly_close(const Scanner *scanner, const TSLexer *lexer) {
    const Tag *parent = scanner->current == 0 ? NULL : &scanner->frames.contents[scanner->current - 1].tag;
    if (!parent) return false;
    return lexer->lookahead == '/' || (TAG_FLAGS[parent->type] & TAG_ENDS_ON_OPEN);
}

static bool in_svg(const Scanner *scanner) {
    Tag svg = {.type = SVG};
    return has_open_tag(scanner, &svg);
}

// HTML reads `<image>` as `<img>`, while SVG has an `image` element with an end tag.
static bool is_void_element(const Scanner *scanner, const Tag *tag) {
    return tag_is_void(tag) && !(tag->type == IMAGE && in_svg(scanner));
}

// code-gauge-allow functionCognitiveComplexity -- The attribute states share one lookahead scan; extracting transitions would only relocate the state machine.
static bool at_self_closing_tag(TSLexer *lexer) {
    int32_t previous = 0;
    bool in_unquoted_value = false;
    while (!at_eof(lexer) && lexer->lookahead != '>') {
        int32_t current = lexer->lookahead;
        advance(lexer);
        if (previous == '=') {
            if (is_attribute_whitespace(current)) continue;
            in_unquoted_value = current != '"' && current != '\'';
            while (!in_unquoted_value && !at_eof(lexer) && lexer->lookahead != current) advance(lexer);
            if (!in_unquoted_value) advance(lexer);
        } else if (is_attribute_whitespace(current)) {
            in_unquoted_value = false;
        }
        previous = current;
    }
    return previous == '/' && !in_unquoted_value;
}

static bool scan_start_tag_name(Scanner *scanner, TSLexer *lexer) {
    Tag tag;
    if (!scan_tag(lexer, &tag)) return false;
    lexer->mark_end(lexer);
    push_tag(scanner, tag);
    lexer->result_symbol = START_TAG_NAME;
    if (is_void_element(scanner, &tag)) {
        lexer->result_symbol = VOID_START_TAG_NAME;
    } else if ((tag.type == SCRIPT || tag.type == STYLE) && !(in_svg(scanner) && at_self_closing_tag(lexer))) {
        lexer->result_symbol = tag.type == SCRIPT ? SCRIPT_START_TAG_NAME : STYLE_START_TAG_NAME;
    }
    return true;
}

static bool scan_end_tag_name(Scanner *scanner, TSLexer *lexer, bool valid_end_tag) {
    Tag tag;
    if (!scan_tag(lexer, &tag)) {
        return false;
    }

    lexer->mark_end(lexer);
    if (valid_end_tag && scanner->current > 0 && tag_eq(top_tag(scanner), &tag)) {
        pop_tag(scanner);
        lexer->result_symbol = END_TAG_NAME;
    } else {
        lexer->result_symbol = ERRONEOUS_END_TAG_NAME;
    }

    tag_free(&tag);
    return true;
}

static bool scan_self_closing_tag_delimiter(Scanner *scanner, TSLexer *lexer) {
    advance(lexer);
    if (lexer->lookahead == '>') {
        advance(lexer);
        Tag *tag = top_tag(scanner);
        if (tag) {
            if ((tag->type != SCRIPT && tag->type != STYLE) || in_svg(scanner)) pop_tag(scanner);
            lexer->result_symbol = SELF_CLOSING_TAG_DELIMITER;
        }
        return true;
    }
    return false;
}

static bool scan_tag_syntax(Scanner *scanner, TSLexer *lexer, const bool *valid_symbols);
static bool scan_markup_open(Scanner *scanner, TSLexer *lexer, const bool *valid_symbols);
static bool scan_end_tag_close(TSLexer *lexer);

static bool accepts_start_tag(const bool *valid_symbols) {
    return valid_symbols[START_TAG_NAME] || valid_symbols[VOID_START_TAG_NAME];
}

// code-gauge-allow functionCognitiveComplexity -- Dispatch order keeps implicit closes, raw and ordinary text, and tag tokens in their required order.
static bool scan(Scanner *scanner, TSLexer *lexer, const bool *valid_symbols) {
    if (valid_symbols[IMPLICIT_END_TAG] && !valid_symbols[SELF_CLOSING_TAG_DELIMITER] &&
        top_tag(scanner) && is_void_element(scanner, top_tag(scanner))) {
        lexer->mark_end(lexer);
        pop_tag(scanner);
        lexer->result_symbol = IMPLICIT_END_TAG;
        return true;
    }

    if (valid_symbols[IMPLICIT_END_TAG] && at_eof(lexer) && scanner->current) {
        pop_tag(scanner);
        lexer->result_symbol = IMPLICIT_END_TAG;
        return true;
    }

    bool in_content = !accepts_start_tag(valid_symbols) && !valid_symbols[END_TAG_NAME];
    if (valid_symbols[RAW_TEXT] && in_content) {
        return scan_raw_text(scanner, lexer);
    }

    ElementTextMode mode = in_content ? element_text_mode(scanner) : ELEMENT_TEXT_NONE;
    if (valid_symbols[TEXT_ENTITY] && in_content && lexer->lookahead == '&' &&
        (mode == ELEMENT_TEXT_NONE || mode == ELEMENT_TEXT_RCDATA)) {
        return scan_text_entity(lexer, TEXT_ENTITY);
    }

    if (valid_symbols[ELEMENT_TEXT] && mode != ELEMENT_TEXT_NONE) {
        return scan_element_text(scanner, lexer, mode);
    }

    if (scan_contiguous_attribute_content(lexer, valid_symbols)) {
        return true;
    }

    if (valid_symbols[ATTRIBUTE_ENTITY] && !valid_symbols[UNQUOTED_ATTRIBUTE_ENTITY] && lexer->lookahead == '/') {
        return false;
    }

    return scan_tag_syntax(scanner, lexer, valid_symbols);
}

// code-gauge-allow functionCognitiveComplexity -- Dispatch depends on the lexer state and external token validity; separating cases would only move the branches.
static bool scan_tag_syntax(Scanner *scanner, TSLexer *lexer, const bool *valid_symbols) {
    bool valid_start_tag = accepts_start_tag(valid_symbols);
    bool valid_tag_name = valid_start_tag || valid_symbols[END_TAG_NAME] ||
                          valid_symbols[ERRONEOUS_END_TAG_NAME];
    bool in_tag = valid_tag_name || valid_symbols[SELF_CLOSING_TAG_DELIMITER] ||
                  valid_symbols[UNQUOTED_ATTRIBUTE_ENTITY] || valid_symbols[END_TAG_CLOSE];
    if (is_unicode_whitespace(lexer->lookahead) && !in_tag) {
        return false;
    }

    while (is_attribute_whitespace(lexer->lookahead)) {
        skip(lexer);
    }
    if (valid_symbols[UNQUOTED_ATTRIBUTE_ENTITY] && !accepts_start_tag(valid_symbols) && lexer->lookahead == '&') {
        return scan_attribute_entity(lexer, UNQUOTED_ATTRIBUTE_ENTITY, ATTRIBUTE_FRAGMENT);
    }

    if (valid_symbols[EMPTY_ATTRIBUTE_VALUE] && !valid_start_tag && lexer->lookahead == '>') {
        lexer->result_symbol = EMPTY_ATTRIBUTE_VALUE;
        return true;
    }
    if (valid_symbols[END_TAG_CLOSE] && !valid_tag_name) {
        return scan_end_tag_close(lexer);
    }

    switch (lexer->lookahead) {
        case '<':
            return scan_markup_open(scanner, lexer, valid_symbols);

        case '/':
            if (valid_symbols[SELF_CLOSING_TAG_DELIMITER] && !accepts_start_tag(valid_symbols) &&
                !valid_symbols[END_TAG_NAME]) {
                return scan_self_closing_tag_delimiter(scanner, lexer);
            }
            break;

        default:
            if (!valid_tag_name || valid_symbols[RAW_TEXT]) return false;
            return valid_start_tag ? scan_start_tag_name(scanner, lexer)
                                   : scan_end_tag_name(scanner, lexer, valid_symbols[END_TAG_NAME]);
    }

    return false;
}

static bool scan_markup_open(Scanner *scanner, TSLexer *lexer, const bool *valid_symbols) {
    lexer->mark_end(lexer);
    advance(lexer);
    if (valid_symbols[COMMENT] && lexer->lookahead == '!') {
        advance(lexer);
        bool dash = lexer->lookahead == '-';
        bool matched = dash ? scan_raw_name(lexer, "--", 2) : scan_raw_name(lexer, "DOCTYPE", 7);
        if (matched && !dash) return false;
        scan_comment(lexer, matched);
        return true;
    }
    if (lexer->lookahead == '?') {
        return scan_processing_instruction(lexer, valid_symbols);
    }
    if (valid_symbols[ELEMENT_TEXT] && lexer->lookahead != '/' && !html_entity_alpha(lexer->lookahead)) {
        while (!at_eof(lexer) && lexer->lookahead != '<' && lexer->lookahead != '&') advance(lexer);
        lexer->mark_end(lexer);
        lexer->result_symbol = ELEMENT_TEXT;
        return true;
    }
    return valid_symbols[IMPLICIT_END_TAG] && scan_implicit_end_tag(scanner, lexer);
}

// Accepting the end of the input keeps repeated unterminated end tags from scanning the rest of the input each time.
static bool scan_end_tag_close(TSLexer *lexer) {
    while (!at_eof(lexer) && lexer->lookahead != '>') advance(lexer);
    advance(lexer);
    lexer->result_symbol = END_TAG_CLOSE;
    return true;
}

static bool scan_contiguous_attribute_content(TSLexer *lexer, const bool *valid_symbols) {
    if (accepts_start_tag(valid_symbols) || at_eof(lexer)) {
        return false;
    }
    if (valid_symbols[ATTRIBUTE_FRAGMENT] && valid_symbols[SELF_CLOSING_TAG_DELIMITER] &&
        is_unquoted_attribute_content(lexer->lookahead)) {
        return scan_unquoted_attribute_fragment(lexer);
    }
    return valid_symbols[ATTRIBUTE_ENTITY] && lexer->lookahead == '&' &&
           scan_attribute_entity(lexer, ATTRIBUTE_ENTITY, ATTRIBUTE_FRAGMENT);
}

static bool scan_unquoted_attribute_fragment(TSLexer *lexer) {
    do {
        advance(lexer);
    } while (!at_eof(lexer) && is_unquoted_attribute_content(lexer->lookahead));
    lexer->mark_end(lexer);
    lexer->result_symbol = ATTRIBUTE_FRAGMENT;
    return true;
}

static bool is_unquoted_attribute_content(int32_t character) {
    return !is_attribute_whitespace(character) && character != '>' && character != '&';
}

static bool is_attribute_whitespace(int32_t character) {
    return (character >= '\t' && character <= '\r') || character == ' ';
}

void *tree_sitter_html_external_scanner_create(void) {
    Scanner *scanner = (Scanner *)ts_calloc(1, sizeof(Scanner));
    return scanner;
}

bool tree_sitter_html_external_scanner_scan(void *payload, TSLexer *lexer, const bool *valid_symbols) {
    Scanner *scanner = (Scanner *)payload;
    return scan(scanner, lexer, valid_symbols);
}

unsigned tree_sitter_html_external_scanner_serialize(void *payload, char *buffer) {
    Scanner *scanner = (Scanner *)payload;
    return serialize(scanner, buffer);
}

void tree_sitter_html_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {
    Scanner *scanner = (Scanner *)payload;
    deserialize(scanner, buffer, length);
}

void tree_sitter_html_external_scanner_destroy(void *payload) {
    Scanner *scanner = (Scanner *)payload;
    for (unsigned i = 0; i < scanner->frames.size; i++) {
        tag_free(&scanner->frames.contents[i].tag);
    }
    array_delete(&scanner->frames);
    array_delete(&scanner->names);
    ts_free(scanner);
}

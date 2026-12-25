#ifndef TREE_SITTER_HTML_TAG_H_
#define TREE_SITTER_HTML_TAG_H_

#include "tree_sitter/array.h"
#include "tree_sitter/parser.h"

#include <string.h>
#include <wctype.h>

#define TAG_NAME_MAX_LENGTH 10

enum {
    TAG_VOID = 1 << 0,
    TAG_CLOSES_PARAGRAPH = 1 << 1,
    TAG_STARTS_TABLE_SECTION = 1 << 2,
    TAG_ALLOWED_IN_HEAD = 1 << 3,
    TAG_ENDS_ON_OPEN = 1 << 4,
    TAG_RAW = 1 << 5,
    TAG_RCDATA = 1 << 6,
};

// Lists only the names that affect parsing, grouped by length so that the name table needs no separators or lengths.
#define TAGS_1(TAG) \
    TAG(P, TAG_CLOSES_PARAGRAPH | TAG_ENDS_ON_OPEN)

#define TAGS_2(TAG) \
    TAG(BR, TAG_VOID) \
    TAG(DD, TAG_CLOSES_PARAGRAPH | TAG_ENDS_ON_OPEN) \
    TAG(DL, TAG_CLOSES_PARAGRAPH) \
    TAG(DT, TAG_CLOSES_PARAGRAPH | TAG_ENDS_ON_OPEN) \
    TAG(H1, TAG_CLOSES_PARAGRAPH) \
    TAG(H2, TAG_CLOSES_PARAGRAPH) \
    TAG(H3, TAG_CLOSES_PARAGRAPH) \
    TAG(H4, TAG_CLOSES_PARAGRAPH) \
    TAG(H5, TAG_CLOSES_PARAGRAPH) \
    TAG(H6, TAG_CLOSES_PARAGRAPH) \
    TAG(HR, TAG_VOID | TAG_CLOSES_PARAGRAPH) \
    TAG(LI, TAG_CLOSES_PARAGRAPH | TAG_ENDS_ON_OPEN) \
    TAG(OL, TAG_CLOSES_PARAGRAPH) \
    TAG(RB, TAG_ENDS_ON_OPEN) \
    TAG(RP, TAG_ENDS_ON_OPEN) \
    TAG(RT, TAG_ENDS_ON_OPEN) \
    TAG(TD, TAG_CLOSES_PARAGRAPH | TAG_ENDS_ON_OPEN) \
    TAG(TH, TAG_CLOSES_PARAGRAPH | TAG_ENDS_ON_OPEN) \
    TAG(TR, TAG_CLOSES_PARAGRAPH | TAG_ENDS_ON_OPEN) \
    TAG(UL, TAG_CLOSES_PARAGRAPH)

#define TAGS_3(TAG) \
    TAG(COL, TAG_VOID | TAG_CLOSES_PARAGRAPH | TAG_STARTS_TABLE_SECTION) \
    TAG(DIV, TAG_CLOSES_PARAGRAPH) \
    TAG(IMG, TAG_VOID) \
    TAG(NAV, TAG_CLOSES_PARAGRAPH) \
    TAG(PRE, TAG_CLOSES_PARAGRAPH) \
    TAG(SVG, 0) \
    TAG(WBR, TAG_VOID) \
    TAG(XMP, TAG_RAW)

#define TAGS_4(TAG) \
    TAG(AREA, TAG_VOID) \
    TAG(BASE, TAG_VOID | TAG_ALLOWED_IN_HEAD) \
    TAG(FORM, TAG_CLOSES_PARAGRAPH) \
    TAG(HEAD, TAG_ENDS_ON_OPEN) \
    TAG(LINK, TAG_VOID | TAG_ALLOWED_IN_HEAD) \
    TAG(MAIN, TAG_CLOSES_PARAGRAPH) \
    TAG(MENU, TAG_CLOSES_PARAGRAPH) \
    TAG(META, TAG_VOID | TAG_ALLOWED_IN_HEAD)

#define TAGS_5(TAG) \
    TAG(ASIDE, TAG_CLOSES_PARAGRAPH) \
    TAG(EMBED, TAG_VOID) \
    TAG(FRAME, TAG_VOID) \
    TAG(IMAGE, TAG_VOID) \
    TAG(INPUT, TAG_VOID) \
    TAG(PARAM, TAG_VOID) \
    TAG(STYLE, TAG_ALLOWED_IN_HEAD) \
    TAG(TABLE, TAG_CLOSES_PARAGRAPH) \
    TAG(TBODY, TAG_CLOSES_PARAGRAPH | TAG_STARTS_TABLE_SECTION | TAG_ENDS_ON_OPEN) \
    TAG(TFOOT, TAG_CLOSES_PARAGRAPH | TAG_STARTS_TABLE_SECTION | TAG_ENDS_ON_OPEN) \
    TAG(THEAD, TAG_CLOSES_PARAGRAPH | TAG_STARTS_TABLE_SECTION | TAG_ENDS_ON_OPEN) \
    TAG(TITLE, TAG_ALLOWED_IN_HEAD | TAG_RCDATA) \
    TAG(TRACK, TAG_VOID)

#define TAGS_6(TAG) \
    TAG(DIALOG, TAG_CLOSES_PARAGRAPH) \
    TAG(FIGURE, TAG_CLOSES_PARAGRAPH) \
    TAG(FOOTER, TAG_CLOSES_PARAGRAPH) \
    TAG(HEADER, TAG_CLOSES_PARAGRAPH) \
    TAG(HGROUP, TAG_CLOSES_PARAGRAPH) \
    TAG(IFRAME, TAG_RAW) \
    TAG(KEYGEN, TAG_VOID) \
    TAG(NEXTID, TAG_VOID) \
    TAG(OPTION, TAG_ENDS_ON_OPEN) \
    TAG(SCRIPT, TAG_ALLOWED_IN_HEAD) \
    TAG(SEARCH, TAG_CLOSES_PARAGRAPH) \
    TAG(SOURCE, TAG_VOID)

#define TAGS_7(TAG) \
    TAG(ADDRESS, TAG_CLOSES_PARAGRAPH) \
    TAG(ARTICLE, TAG_CLOSES_PARAGRAPH) \
    TAG(BGSOUND, TAG_VOID | TAG_ALLOWED_IN_HEAD) \
    TAG(CAPTION, TAG_CLOSES_PARAGRAPH | TAG_STARTS_TABLE_SECTION | TAG_ENDS_ON_OPEN) \
    TAG(COMMAND, TAG_VOID) \
    TAG(DETAILS, TAG_CLOSES_PARAGRAPH) \
    TAG(ISINDEX, TAG_VOID) \
    TAG(NOEMBED, TAG_RAW) \
    TAG(SECTION, TAG_CLOSES_PARAGRAPH) \
    TAG(SUMMARY, TAG_CLOSES_PARAGRAPH)

#define TAGS_8(TAG) \
    TAG(BASEFONT, TAG_VOID | TAG_ALLOWED_IN_HEAD) \
    TAG(COLGROUP, TAG_CLOSES_PARAGRAPH | TAG_STARTS_TABLE_SECTION | TAG_ENDS_ON_OPEN) \
    TAG(FIELDSET, TAG_CLOSES_PARAGRAPH) \
    TAG(MENUITEM, TAG_VOID) \
    TAG(NOFRAMES, TAG_ALLOWED_IN_HEAD | TAG_RAW) \
    TAG(NOSCRIPT, TAG_ALLOWED_IN_HEAD) \
    TAG(OPTGROUP, TAG_ENDS_ON_OPEN) \
    TAG(TEMPLATE, TAG_ALLOWED_IN_HEAD) \
    TAG(TEXTAREA, TAG_RCDATA)

#define TAGS_9(TAG) \
    TAG(PLAINTEXT, 0)

#define TAGS_10(TAG) \
    TAG(BLOCKQUOTE, TAG_CLOSES_PARAGRAPH) \
    TAG(FIGCAPTION, TAG_CLOSES_PARAGRAPH)

#define TAG_TYPE(name, flags) name,
#define TAG_FLAG(name, flags) flags,
#define TAG_STRING(name, flags) #name

typedef enum {
    TAGS_1(TAG_TYPE)
    TAGS_2(TAG_TYPE)
    TAGS_3(TAG_TYPE)
    TAGS_4(TAG_TYPE)
    TAGS_5(TAG_TYPE)
    TAGS_6(TAG_TYPE)
    TAGS_7(TAG_TYPE)
    TAGS_8(TAG_TYPE)
    TAGS_9(TAG_TYPE)
    TAGS_10(TAG_TYPE)
    CUSTOM,
} TagType;

static const uint8_t TAG_FLAGS[] = {
    TAGS_1(TAG_FLAG)
    TAGS_2(TAG_FLAG)
    TAGS_3(TAG_FLAG)
    TAGS_4(TAG_FLAG)
    TAGS_5(TAG_FLAG)
    TAGS_6(TAG_FLAG)
    TAGS_7(TAG_FLAG)
    TAGS_8(TAG_FLAG)
    TAGS_9(TAG_FLAG)
    TAGS_10(TAG_FLAG)
    0,
};

static const struct {
    const char *names;
    uint8_t first;
} TAG_NAMES[TAG_NAME_MAX_LENGTH + 1] = {
    [1] = {TAGS_1(TAG_STRING), P},
    [2] = {TAGS_2(TAG_STRING), BR},
    [3] = {TAGS_3(TAG_STRING), COL},
    [4] = {TAGS_4(TAG_STRING), AREA},
    [5] = {TAGS_5(TAG_STRING), ASIDE},
    [6] = {TAGS_6(TAG_STRING), DIALOG},
    [7] = {TAGS_7(TAG_STRING), ADDRESS},
    [8] = {TAGS_8(TAG_STRING), BASEFONT},
    [9] = {TAGS_9(TAG_STRING), PLAINTEXT},
    [10] = {TAGS_10(TAG_STRING), BLOCKQUOTE},
};

typedef Array(char) String;

#define TAG_INLINE_CAPACITY (sizeof(String) >= 16 ? 22 : 14)
#define TAG_HEAP_MARKER 0xFF

typedef struct {
    union {
        char inline_name[TAG_INLINE_CAPACITY];
        String custom_tag_name;
    };
    uint8_t type;
    uint8_t inline_size;
} Tag;

static inline const char *tag_custom_name(const Tag *tag, unsigned *size);
static void scan_custom_tag_tail(TSLexer *lexer, Tag *tag, const char *prefix, unsigned length);
static inline Tag tag_from_slice(const char *contents, unsigned size);
static TagType tag_type_for_name_slice(const char *contents, unsigned size);
static inline bool is_tag_name_char(int32_t character);
static inline bool is_html_whitespace(int32_t character);
static inline int32_t ascii_upper(int32_t character);
static void append_utf8(String *text, uint32_t character);
static bool slice_eq(const char *contents, unsigned size, const char *expected, unsigned expected_size);

static inline bool at_eof(const TSLexer *lexer) {
    return lexer->lookahead == 0 && lexer->eof(lexer);
}

static inline bool is_unicode_whitespace(int32_t c) {
    return c >= 0 && (c < 0x80 ? (c == ' ' || (uint32_t)(c - '\t') < 5) : iswspace((wint_t)c) != 0);
}

#define SLICE_EQ_LITERAL(contents, size, literal) \
    slice_eq((contents), (size), (literal), sizeof(literal) - 1)

static inline const char *tag_custom_name(const Tag *tag, unsigned *size) {
    if (tag->inline_size == TAG_HEAP_MARKER) {
        *size = tag->custom_tag_name.size;
        return tag->custom_tag_name.contents;
    }
    *size = tag->inline_size;
    return tag->inline_name;
}

static bool scan_tag(TSLexer *lexer, Tag *tag) {
    *tag = (Tag){.type = CUSTOM, .inline_size = 0};
    int32_t first = ascii_upper(lexer->lookahead);
    if (first < 'A' || first > 'Z') return false;
    char buffer[32];
    unsigned length = 0;
    while (is_tag_name_char(lexer->lookahead)) {
        int32_t character = ascii_upper(lexer->lookahead);
        if (character < 0x80 && length < sizeof(buffer)) {
            buffer[length++] = (char)character;
            lexer->advance(lexer, false);
            continue;
        }
        scan_custom_tag_tail(lexer, tag, buffer, length);
        return true;
    }
    *tag = tag_from_slice(buffer, length);
    return true;
}

static void scan_custom_tag_tail(TSLexer *lexer, Tag *tag, const char *prefix, unsigned length) {
    String *name = &tag->custom_tag_name;
    *name = (String)array_new();
    tag->inline_size = TAG_HEAP_MARKER;
    array_reserve(name, length + 16);
    if (length > 0) {
        memcpy(name->contents, prefix, length);
        name->size = length;
    }
    do {
        append_utf8(name, ascii_upper(lexer->lookahead));
        lexer->advance(lexer, false);
    } while (is_tag_name_char(lexer->lookahead));
}

static inline Tag tag_from_slice(const char *contents, unsigned size) {
    Tag tag = {.type = (uint8_t)tag_type_for_name_slice(contents, size), .inline_size = 0};
    if (tag.type != CUSTOM || size == 0) return tag;
    if (size <= TAG_INLINE_CAPACITY) {
        memcpy(tag.inline_name, contents, size);
        tag.inline_size = (uint8_t)size;
        return tag;
    }
    tag.custom_tag_name = (String)array_new();
    tag.inline_size = TAG_HEAP_MARKER;
    array_reserve(&tag.custom_tag_name, size);
    memcpy(tag.custom_tag_name.contents, contents, size);
    tag.custom_tag_name.size = size;
    return tag;
}

static TagType tag_type_for_name_slice(const char *contents, unsigned size) {
    if (size > TAG_NAME_MAX_LENGTH || !TAG_NAMES[size].names) return CUSTOM;
    unsigned type = TAG_NAMES[size].first;
    for (const char *name = TAG_NAMES[size].names; *name; name += size, type++) {
        if (*contents == *name && memcmp(contents, name, size) == 0) return (TagType)type;
    }
    return CUSTOM;
}

static inline void tag_free(Tag *tag) {
    if (tag->type == CUSTOM && tag->inline_size == TAG_HEAP_MARKER) {
        array_delete(&tag->custom_tag_name);
    }
}

static inline bool tag_is_void(const Tag *self) {
    return TAG_FLAGS[self->type] & TAG_VOID;
}

static inline bool tag_eq(const Tag *self, const Tag *other) {
    if (self->type != other->type) return false;
    if (self->type == CUSTOM) {
        unsigned self_size = 0;
        unsigned other_size = 0;
        const char *self_contents = tag_custom_name(self, &self_size);
        const char *other_contents = tag_custom_name(other, &other_size);
        return slice_eq(self_contents, self_size, other_contents, other_size);
    }
    return true;
}

static bool slice_eq(const char *contents, unsigned size, const char *expected, unsigned expected_size) {
    if (size != expected_size) return false;
    for (unsigned i = 0; i < size; i++) {
        if (contents[i] != expected[i]) return false;
    }
    return true;
}

// code-gauge-allow functionNcss -- Each case is one parent's implied-end-tag rule; splitting the dispatch would only relocate the cases.
static bool tag_can_contain(Tag *self, const Tag *other) {
    TagType child = other->type;

    switch (self->type) {
        case HEAD:
            return TAG_FLAGS[child] & TAG_ALLOWED_IN_HEAD;

        case LI:
            return child != LI;

        case DT:
        case DD:
            return child != DT && child != DD;

        case P:
            return !(TAG_FLAGS[child] & TAG_CLOSES_PARAGRAPH);

        case COLGROUP:
            return child == COL;

        case RB:
        case RT:
        case RP:
            return child != RB && child != RT && child != RP;

        case OPTGROUP:
            return child != OPTGROUP;

        case OPTION:
            return child != OPTION && child != OPTGROUP;

        case THEAD:
        case TBODY:
        case TFOOT:
            return !(TAG_FLAGS[child] & TAG_STARTS_TABLE_SECTION);

        case TR:
            return child != TR && !(TAG_FLAGS[child] & TAG_STARTS_TABLE_SECTION);

        case CAPTION:
        case TD:
        case TH:
            return child != TD && child != TH && child != TR && !(TAG_FLAGS[child] & TAG_STARTS_TABLE_SECTION);

        default:
            return true;
    }
}

static inline const char *tag_type_name(TagType type, unsigned *length) {
    unsigned size = TAG_NAME_MAX_LENGTH;
    while (type < TAG_NAMES[size].first) size--;
    *length = size;
    return TAG_NAMES[size].names + (type - TAG_NAMES[size].first) * size;
}

static inline bool is_tag_name_char(int32_t character) {
    return character != 0 && !is_html_whitespace(character) && character != '/' && character != '>';
}

static inline bool is_html_whitespace(int32_t character) {
    return character == ' ' || character == '\t' || character == '\n' || character == '\r' || character == '\f';
}

static inline int32_t ascii_upper(int32_t character) {
    return character >= 'a' && character <= 'z' ? character - 'a' + 'A' : character;
}

static void append_utf8(String *text, uint32_t character) {
    if (character < 0x80) {
        array_push(text, character);
        return;
    }
    unsigned continuation_count = character < 0x800 ? 1 : character < 0x10000 ? 2 : 3;
    uint8_t prefix = continuation_count == 1 ? 0xC0 : continuation_count == 2 ? 0xE0 : 0xF0;
    array_push(text, prefix | (character >> (6 * continuation_count)));
    while (continuation_count) {
        continuation_count--;
        array_push(text, 0x80 | ((character >> (6 * continuation_count)) & 0x3F));
    }
}

#endif

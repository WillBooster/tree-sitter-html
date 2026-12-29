#include "../../src/characterReference.h"
#include "../../src/lexer.h"

enum TokenType { COMMENT, ENTITY, LITERAL, TAG_END, UNFINISHED };

static bool scan_markup(TSLexer *lexer);
static void scan_tag_end(TSLexer *lexer);
static void scan_attribute_value(TSLexer *lexer);
static bool is_space(int32_t c);

bool tree_sitter_html_tokens_external_scanner_scan(void *payload, TSLexer *lexer, const bool *valid_symbols) {
    if (valid_symbols[TAG_END] && !valid_symbols[COMMENT]) {
        scan_tag_end(lexer);
        return true;
    }
    if (lexer->lookahead == '&' && valid_symbols[ENTITY]) return scan_entity(lexer, false, ENTITY, LITERAL);
    return lexer->lookahead == '<' && valid_symbols[COMMENT] && scan_markup(lexer);
}

static bool scan_markup(TSLexer *lexer) {
    advance(lexer);
    if (html_entity_alpha(lexer->lookahead)) return false;
    if (lexer->lookahead == '!') {
        advance(lexer);
        unsigned dashes = 0;
        while (dashes < 2 && lexer->lookahead == '-') {
            advance(lexer);
            dashes++;
        }
        scan_comment(lexer, dashes == 2, COMMENT);
    } else if (lexer->lookahead == '?') {
        scan_comment(lexer, false, COMMENT);
    } else if (lexer->lookahead == '/') {
        advance(lexer);
        if (html_entity_alpha(lexer->lookahead)) return false;
        if (at_eof(lexer)) lexer->result_symbol = LITERAL;
        else scan_comment(lexer, false, COMMENT);
    } else {
        lexer->result_symbol = LITERAL;
    }
    return true;
}

static void scan_tag_end(TSLexer *lexer) {
    while (!at_eof(lexer) && lexer->lookahead != '>') {
        int32_t first = lexer->lookahead;
        advance(lexer);
        if (is_space(first) || first == '/') continue;
        // In the before-attribute-name state even '=' starts a name.
        while (!at_eof(lexer) && !is_space(lexer->lookahead) && lexer->lookahead != '/' &&
               lexer->lookahead != '>' && lexer->lookahead != '=') advance(lexer);
        while (is_space(lexer->lookahead)) advance(lexer);
        if (lexer->lookahead == '=') scan_attribute_value(lexer);
    }
    if (at_eof(lexer)) {
        lexer->result_symbol = UNFINISHED;
    } else {
        advance(lexer);
        lexer->result_symbol = TAG_END;
    }
}

static void scan_attribute_value(TSLexer *lexer) {
    advance(lexer);
    while (is_space(lexer->lookahead)) advance(lexer);
    int32_t quote = lexer->lookahead;
    if (quote == '"' || quote == '\'') {
        advance(lexer);
        while (!at_eof(lexer) && lexer->lookahead != quote) advance(lexer);
        if (!at_eof(lexer)) advance(lexer);
    } else {
        while (!at_eof(lexer) && !is_space(lexer->lookahead) && lexer->lookahead != '>') advance(lexer);
    }
}

static bool is_space(int32_t c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f';
}

void *tree_sitter_html_tokens_external_scanner_create(void) { return NULL; }
void tree_sitter_html_tokens_external_scanner_destroy(void *payload) {}
unsigned tree_sitter_html_tokens_external_scanner_serialize(void *payload, char *buffer) { return 0; }
void tree_sitter_html_tokens_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {}

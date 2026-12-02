#ifndef TREE_SITTER_HTML_CHARACTER_REFERENCE_H_
#define TREE_SITTER_HTML_CHARACTER_REFERENCE_H_

#include "tree_sitter/parser.h"
#include "entities.h"

#include <string.h>

static bool scan_character_reference(TSLexer *lexer, bool attribute);
static bool scan_numeric_reference(TSLexer *lexer);
static bool scan_named_reference(TSLexer *lexer, bool attribute);
static bool mark_named_reference(TSLexer *lexer, const char *name, unsigned length, bool attribute);
static bool contains_entity(const char *entries, unsigned count, const char *name, unsigned length);
static bool html_entity_alpha(int32_t character);
static bool html_entity_digit(int32_t character, bool hexadecimal);

static bool scan_attribute_entity(TSLexer *lexer, TSSymbol symbol, TSSymbol ampersand) {
    lexer->advance(lexer, false);
    lexer->mark_end(lexer);
    lexer->result_symbol = scan_character_reference(lexer, true) ? symbol : ampersand;
    return true;
}

static bool scan_text_entity(TSLexer *lexer, TSSymbol symbol) {
    lexer->advance(lexer, false);
    if (!scan_character_reference(lexer, false)) return false;
    lexer->result_symbol = symbol;
    return true;
}

static bool scan_character_reference(TSLexer *lexer, bool attribute) {
    if (lexer->lookahead != '#') return scan_named_reference(lexer, attribute);
    if (!scan_numeric_reference(lexer)) return false;
    if (lexer->lookahead == ';') lexer->advance(lexer, false);
    lexer->mark_end(lexer);
    return true;
}

static bool scan_numeric_reference(TSLexer *lexer) {
    lexer->advance(lexer, false);
    bool hexadecimal = lexer->lookahead == 'x' || lexer->lookahead == 'X';
    if (hexadecimal) {
        lexer->advance(lexer, false);
    }
    bool has_digits = false;
    while (html_entity_digit(lexer->lookahead, hexadecimal)) {
        has_digits = true;
        lexer->advance(lexer, false);
    }
    return has_digits;
}

static bool scan_named_reference(TSLexer *lexer, bool attribute) {
    if (!html_entity_alpha(lexer->lookahead)) return false;
    char name[HTML_ENTITY_NAME_MAX_LENGTH];
    bool matched = false;
    for (unsigned length = 0; length < sizeof(name);) {
        name[length++] = (char)lexer->lookahead;
        lexer->advance(lexer, false);
        bool continues = html_entity_alpha(lexer->lookahead) || html_entity_digit(lexer->lookahead, false);
        if ((!attribute || !continues) && mark_named_reference(lexer, name, length, attribute)) {
            matched = true;
        }
        if (!continues) break;
    }
    return matched;
}

static bool mark_named_reference(TSLexer *lexer, const char *name, unsigned length, bool attribute) {
    bool terminated = lexer->lookahead == ';';
    if (!terminated && attribute && lexer->lookahead == '=') return false;
    HtmlEntityBucket bucket = HTML_ENTITY_BUCKETS[length];
    const char *entries = HTML_ENTITY_NAMES + bucket.offset;
    if (!contains_entity(entries, bucket.legacy_count, name, length) &&
        !(terminated && contains_entity(entries + bucket.legacy_count * length,
                                        bucket.count - bucket.legacy_count, name, length))) {
        return false;
    }
    if (terminated) lexer->advance(lexer, false);
    lexer->mark_end(lexer);
    return true;
}

static bool contains_entity(const char *entries, unsigned count, const char *name, unsigned length) {
    unsigned low = 0;
    unsigned high = count;
    while (low < high) {
        unsigned middle = low + (high - low) / 2;
        int order = memcmp(name, entries + middle * length, length);
        if (order < 0) high = middle;
        else if (order > 0) low = middle + 1;
        else return true;
    }
    return false;
}

static bool html_entity_alpha(int32_t character) {
    return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z');
}

static bool html_entity_digit(int32_t character, bool hexadecimal) {
    return (character >= '0' && character <= '9') ||
           (hexadecimal && ((character >= 'a' && character <= 'f') ||
                            (character >= 'A' && character <= 'F')));
}

#endif

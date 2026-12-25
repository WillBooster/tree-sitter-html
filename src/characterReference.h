#ifndef TREE_SITTER_HTML_CHARACTER_REFERENCE_H_
#define TREE_SITTER_HTML_CHARACTER_REFERENCE_H_

#include "tree_sitter/parser.h"

#include <string.h>

#define LEGACY_NAME_MAX_LENGTH 6

// The names that the HTML Standard also recognizes without a semicolon, concatenated by length. The standard adds no more.
static const char *const LEGACY_NAMES[LEGACY_NAME_MAX_LENGTH + 1] = {
    "",
    "",
    "GTLTgtlt",
    "AMPETHREGampdegethnotregshyumlyen",
    "AumlCOPYEumlIumlOumlQUOTUumlaumlcentcopyeumliumlmacrnbspordfordmoumlparaquotsect"
    "sup1sup2sup3uumlyuml",
    "AEligAcircAringEcircIcircOcircTHORNUcircacircacuteaeligaringcedilecircicirciexcl"
    "laquomicroocircpoundraquoszligthorntimesucirc",
    "AacuteAgraveAtildeCcedilEacuteEgraveIacuteIgraveNtildeOacuteOgraveOslashOtildeUacute"
    "UgraveYacuteaacuteagraveatildebrvbarccedilcurrendivideeacuteegravefrac12frac14frac34"
    "iacuteigraveiquestmiddotntildeoacuteograveoslashotildeplusmnuacuteugraveyacute",
};

static bool scan_character_reference(TSLexer *lexer, bool attribute);
static bool scan_numeric_reference(TSLexer *lexer);
static bool scan_named_reference(TSLexer *lexer, bool attribute);
static bool is_legacy_name(const char *name, unsigned length);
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

// Every name ending in a semicolon is a reference: valid HTML has no other such names, and their table would take most of
// the Wasm.
static bool scan_named_reference(TSLexer *lexer, bool attribute) {
    if (!html_entity_alpha(lexer->lookahead)) return false;
    char name[LEGACY_NAME_MAX_LENGTH];
    unsigned length = 0;
    bool matched = false;
    do {
        if (length < sizeof(name)) name[length] = (char)lexer->lookahead;
        length++;
        lexer->advance(lexer, false);
        bool continues = html_entity_alpha(lexer->lookahead) || html_entity_digit(lexer->lookahead, false);
        if ((!attribute || (!continues && lexer->lookahead != '=')) && is_legacy_name(name, length)) {
            lexer->mark_end(lexer);
            matched = true;
        }
        if (!continues) break;
    } while (true);
    if (lexer->lookahead != ';') return matched;
    lexer->advance(lexer, false);
    lexer->mark_end(lexer);
    return true;
}

static bool is_legacy_name(const char *name, unsigned length) {
    if (length > LEGACY_NAME_MAX_LENGTH) return false;
    for (const char *entry = LEGACY_NAMES[length]; *entry; entry += length) {
        if (*name == *entry && memcmp(name, entry, length) == 0) return true;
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

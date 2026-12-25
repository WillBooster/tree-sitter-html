#ifndef TREE_SITTER_HTML_CHARACTER_REFERENCE_H_
#define TREE_SITTER_HTML_CHARACTER_REFERENCE_H_

#include "tree_sitter/parser.h"

#include <string.h>

#define LEGACY_NAME_MAX_LENGTH 6

typedef struct {
    uint8_t extended_count;
    const char *names;
} LegacyNames;

// The names that the HTML Standard also recognizes without a semicolon, concatenated by length. Each entry starts with the
// extended_count names that begin longer standard names, as `not` begins `notin`. The standard adds no more.
static const LegacyNames LEGACY_NAMES[LEGACY_NAME_MAX_LENGTH + 1] = {
    {0, ""},
    {0, ""},
    {2, "gtlt"
        "GTLT"},
    {1, "not"
        "AMPETHREGampdegethregshyumlyen"},
    {3, "centcopypara"
        "AumlCOPYEumlIumlOumlQUOTUumlaumleumliumlmacrnbspordfordmoumlquotsectsup1sup2"
        "sup3uumlyuml"},
    {1, "times"
        "AEligAcircAringEcircIcircOcircTHORNUcircacircacuteaeligaringcedilecircicirc"
        "iexcllaquomicroocircpoundraquoszligthornucirc"},
    {1, "divide"
        "AacuteAgraveAtildeCcedilEacuteEgraveIacuteIgraveNtildeOacuteOgraveOslashOtilde"
        "UacuteUgraveYacuteaacuteagraveatildebrvbarccedilcurreneacuteegravefrac12frac14"
        "frac34iacuteigraveiquestmiddotntildeoacuteograveoslashotildeplusmnuacuteugrave"
        "yacute"},
};

static bool scan_character_reference(TSLexer *lexer, bool attribute);
static bool scan_numeric_reference(TSLexer *lexer);
static bool scan_named_reference(TSLexer *lexer, bool attribute);
typedef enum { LEGACY_NONE, LEGACY_EXTENDED, LEGACY_COMPLETE } LegacyMatch;

static LegacyMatch match_legacy_name(const char *name, unsigned length);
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
    LegacyMatch match = LEGACY_NONE;
    bool continues = true;
    for (unsigned length = 1; continues && match != LEGACY_COMPLETE; length++) {
        if (length <= sizeof(name)) name[length - 1] = (char)lexer->lookahead;
        lexer->advance(lexer, false);
        continues = html_entity_alpha(lexer->lookahead) || html_entity_digit(lexer->lookahead, false);
        if (attribute && (continues || lexer->lookahead == '=')) continue;
        LegacyMatch current = match_legacy_name(name, length);
        if (current == LEGACY_NONE) continue;
        lexer->mark_end(lexer);
        match = current;
    }
    if (lexer->lookahead != ';') return match != LEGACY_NONE;
    lexer->advance(lexer, false);
    lexer->mark_end(lexer);
    return true;
}

static LegacyMatch match_legacy_name(const char *name, unsigned length) {
    if (length > LEGACY_NAME_MAX_LENGTH) return LEGACY_NONE;
    const char *first = LEGACY_NAMES[length].names;
    for (const char *entry = first; *entry; entry += length) {
        if (*name == *entry && memcmp(name, entry, length) == 0) {
            return entry < first + LEGACY_NAMES[length].extended_count * length ? LEGACY_EXTENDED : LEGACY_COMPLETE;
        }
    }
    return LEGACY_NONE;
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

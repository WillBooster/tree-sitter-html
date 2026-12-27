#ifndef TREE_SITTER_HTML_LEXER_H_
#define TREE_SITTER_HTML_LEXER_H_

#include "tree_sitter/parser.h"

static inline bool at_eof(const TSLexer *lexer) {
    return lexer->lookahead == 0 && lexer->eof(lexer);
}

static inline void advance(TSLexer *lexer) { lexer->advance(lexer, false); }

static void scan_comment(TSLexer *lexer, bool delimited, TSSymbol symbol) {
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
    lexer->result_symbol = symbol;
}

#endif

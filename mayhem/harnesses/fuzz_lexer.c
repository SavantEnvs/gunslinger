/* gs_lexer C-like lexer (gs.h): the tokenizer under every gunslinger text format. The first byte
 * picks which lexer query to mix in, the rest is the text. */
#include "gs_fuzz_common.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 1) return 0;
    uint8_t mode = data[0];
    char* s = gs_fuzz_cstr(data + 1, size - 1);
    if (!s) return 0;
    gs_lexer_t lex = gs_lexer_c_ctor(s);
    uint32_t steps = 0;
    while (lex.can_lex(&lex) && steps++ < 100000) {
        gs_token_t t;
        switch ((mode + steps) % 6) {
            case 0: t = gs_lexer_peek(&lex); (void)gs_token_compare_text(&t, "pipeline"); t = lex.next_token(&lex); break;
            case 1: (void)gs_lexer_require_token_type(&lex, GS_TOKEN_IDENTIFIER); t = gs_lexer_current_token(&lex); break;
            case 2: (void)gs_lexer_find_next_token_type(&lex, GS_TOKEN_LBRACE); t = gs_lexer_current_token(&lex); break;
            case 3: {
                /* advance_before_next_token_type spins forever when the type never appears (callers
                 * only use it once the token is known to follow), so check on a copy first. */
                gs_lexer_t probe = lex;
                if (gs_lexer_find_next_token_type(&probe, GS_TOKEN_RBRACE)) {
                    t = gs_lexer_advance_before_next_token_type(&lex, GS_TOKEN_RBRACE);
                    (void)lex.next_token(&lex);
                } else {
                    t = lex.next_token(&lex);
                }
                break;
            }
            case 4: (void)gs_lexer_require_token_text(&lex, "{"); t = gs_lexer_current_token(&lex); break;
            default: t = lex.next_token(&lex); break;
        }
        (void)gs_token_compare_text(&t, "shader");
        (void)gs_token_compare_type(&t, GS_TOKEN_STRING);
        if (t.type == GS_TOKEN_UNKNOWN && !lex.can_lex(&lex)) break;
    }
    free(s);
    return 0;
}

/* GUI style sheet (.ss) parser: gs_gui_style_sheet_load_from_memory (util/gs_gui.h). */
#include "gs_fuzz_common.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    gs_fuzz_init();
    char* s = gs_fuzz_cstr(data, size);
    if (!s) return 0;
    /* The parser only reads ctx for font/asset lookups; a zeroed context is a valid empty one. */
    gs_gui_context_t* ctx = (gs_gui_context_t*)calloc(1, sizeof(gs_gui_context_t));
    bool ok = false;
    gs_gui_style_sheet_t ss = gs_gui_style_sheet_load_from_memory(ctx, s, size, &ok);
    gs_gui_style_sheet_destroy(&ss);
    free(ctx);
    free(s);
    return 0;
}

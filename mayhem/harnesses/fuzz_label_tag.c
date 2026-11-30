/* GUI label/id tag parsing ("label##id", "#!hidden"): gs_gui_parse_label_tag / gs_gui_parse_id_tag
 * (util/gs_gui.h), run on every widget label. Both ignore ctx. The output buffer size comes from the
 * low 7 bits of the first byte so short buffers are exercised too; its top bit sets
 * GS_GUI_OPT_PARSEIDTAGONLY, which switches gs_gui_parse_id_tag to its lexer path ("label##id" -> "id"). */
#include "gs_fuzz_common.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 1) return 0;
    size_t bsz = (size_t)(data[0] % 128) + 1;
    char* s = gs_fuzz_cstr(data + 1, size - 1);
    char* out = (char*)malloc(bsz);
    if (!s || !out) { free(s); free(out); return 0; }
    memset(out, 0, bsz);
    gs_gui_parse_label_tag(NULL, s, out, bsz);
    memset(out, 0, bsz);
    uint64_t opt = (data[0] & 0x80) ? GS_GUI_OPT_PARSEIDTAGONLY : 0;
    gs_gui_parse_id_tag(NULL, s, out, bsz, opt);
    free(out);
    free(s);
    return 0;
}

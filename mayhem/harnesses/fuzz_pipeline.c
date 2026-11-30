/* gfxt pipeline description (.sf) parser: gs_gfxt_pipeline_load_from_memory_ext (util/gs_gfxt.h).
 * Passes a real directory ("./") so include/relative paths are resolved the way the file loader does. */
#include "gs_fuzz_common.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    gs_fuzz_init();
    char* s = gs_fuzz_cstr(data, size);
    if (!s) return 0;
    gs_gfxt_pipeline_t pip = gs_gfxt_pipeline_load_from_memory_ext(s, size, "./");
    gs_gfxt_pipeline_destroy(&pip); /* the library's own teardown, so heap use stays flat */
    free(s);
    return 0;
}

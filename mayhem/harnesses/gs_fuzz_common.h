/* Shared configuration for the gunslinger fuzz harnesses: headless build (custom platform,
 * graphics and audio backends, no GL/X11), declarations only. The implementation lives in
 * gs_impl.c, compiled once and linked into every harness. */
#ifndef GS_FUZZ_COMMON_H
#define GS_FUZZ_COMMON_H
#define GS_PLATFORM_IMPL_CUSTOM
#define GS_GRAPHICS_IMPL_CUSTOM
#define GS_AUDIO_IMPL_CUSTOM
#define GS_NO_HIJACK_MAIN
#include "gs.h"
#include "util/gs_idraw.h"
#include "util/gs_gui.h"
#include "util/gs_gfxt.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Installs a gs_t instance whose graphics API creates dummy handles (no GPU). Idempotent. */
void gs_fuzz_init(void);

/* Exact-size NUL-terminated heap copy (the parsers take C strings), so ASan sees over-reads. */
static inline char* gs_fuzz_cstr(const uint8_t* data, size_t size)
{
    char* s = (char*)malloc(size + 1);
    if (!s) return NULL;
    if (size) memcpy(s, data, size);
    s[size] = 0;
    return s;
}
#endif

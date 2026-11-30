/* gunslinger implementation TU for the fuzz harnesses, plus no-op backends for the custom
 * platform/graphics/audio layers (the fuzzed parsers never need a window, GPU or audio device). */
#define GS_PLATFORM_IMPL_CUSTOM
#define GS_GRAPHICS_IMPL_CUSTOM
#define GS_AUDIO_IMPL_CUSTOM
#define GS_NO_HIJACK_MAIN
#define GS_IMPL
#include "gs.h"
#define GS_IMMEDIATE_DRAW_IMPL
#include "util/gs_idraw.h"
#define GS_GUI_IMPL
#include "util/gs_gui.h"
#define GS_GFXT_IMPL
#include "util/gs_gfxt.h"

/* ---- platform ---- */
void gs_platform_init(gs_platform_t* p) { (void)p; }
void gs_platform_shutdown(gs_platform_t* p) { (void)p; }
void gs_platform_update_internal(gs_platform_t* p) { (void)p; }
void gs_platform_process_input(gs_platform_input_t* i) { (void)i; }
double gs_platform_elapsed_time() { return 0.0; }
void gs_platform_sleep(float ms) { (void)ms; }
void gs_platform_enable_vsync(int32_t e) { (void)e; }
gs_vec2 gs_platform_framebuffer_sizev(uint32_t h) { (void)h; return gs_v2(800.f, 600.f); }
void gs_platform_set_cursor(uint32_t h, gs_platform_cursor c) { (void)h; (void)c; }
void gs_platform_set_window_close_callback(uint32_t h, gs_window_close_callback_t cb) { (void)h; (void)cb; }
gs_platform_window_t gs_platform_window_create_internal(const gs_platform_window_desc_t* d) { gs_platform_window_t w; (void)d; memset(&w, 0, sizeof(w)); return w; }
const char* gs_platform_window_get_clipboard(uint32_t h) { (void)h; return ""; }
void gs_platform_window_swap_buffer(uint32_t h) { (void)h; }

/* ---- audio ---- */
gs_audio_t* gs_audio_create() { return NULL; }
void gs_audio_destroy(gs_audio_t* a) { (void)a; }
gs_result gs_audio_init(gs_audio_t* a) { (void)a; return GS_RESULT_SUCCESS; }
gs_result gs_audio_shutdown(gs_audio_t* a) { (void)a; return GS_RESULT_SUCCESS; }
gs_handle(gs_audio_source_t) gs_audio_load_from_file(const char* p) { gs_handle(gs_audio_source_t) h = {0}; (void)p; return h; }

/* ---- graphics ---- */
static gs_graphics_t g_fuzz_graphics;
static uint32_t g_fuzz_next_id = 1;
#define GSF_CREATE(NAME, T, D) static gs_handle(T) gsf_##NAME(const D* d) { gs_handle(T) h; (void)d; h.id = g_fuzz_next_id++; return h; }
GSF_CREATE(texture, gs_graphics_texture_t, gs_graphics_texture_desc_t)
GSF_CREATE(uniform, gs_graphics_uniform_t, gs_graphics_uniform_desc_t)
GSF_CREATE(shader, gs_graphics_shader_t, gs_graphics_shader_desc_t)
GSF_CREATE(vbo, gs_graphics_vertex_buffer_t, gs_graphics_vertex_buffer_desc_t)
GSF_CREATE(ibo, gs_graphics_index_buffer_t, gs_graphics_index_buffer_desc_t)
GSF_CREATE(ubo, gs_graphics_uniform_buffer_t, gs_graphics_uniform_buffer_desc_t)
GSF_CREATE(ssbo, gs_graphics_storage_buffer_t, gs_graphics_storage_buffer_desc_t)
GSF_CREATE(fbo, gs_graphics_framebuffer_t, gs_graphics_framebuffer_desc_t)
GSF_CREATE(rp, gs_graphics_renderpass_t, gs_graphics_renderpass_desc_t)
GSF_CREATE(pip, gs_graphics_pipeline_t, gs_graphics_pipeline_desc_t)
/* Destroy is a no-op (the dummy handles own nothing); needed so harnesses can call the library's own
 * destroy functions (gs_gfxt_pipeline_destroy) after each input. */
#define GSF_DESTROY(NAME, T) static void gsf_##NAME##_destroy(gs_handle(T) h) { (void)h; }
GSF_DESTROY(texture, gs_graphics_texture_t)
GSF_DESTROY(uniform, gs_graphics_uniform_t)
GSF_DESTROY(shader, gs_graphics_shader_t)
GSF_DESTROY(vbo, gs_graphics_vertex_buffer_t)
GSF_DESTROY(ibo, gs_graphics_index_buffer_t)
GSF_DESTROY(ubo, gs_graphics_uniform_buffer_t)
GSF_DESTROY(ssbo, gs_graphics_storage_buffer_t)
GSF_DESTROY(fbo, gs_graphics_framebuffer_t)
GSF_DESTROY(rp, gs_graphics_renderpass_t)
GSF_DESTROY(pip, gs_graphics_pipeline_t)

gs_graphics_t* gs_graphics_create() { return &g_fuzz_graphics; }
void gs_graphics_destroy(gs_graphics_t* g) { (void)g; }
void gs_graphics_init(gs_graphics_t* g) { (void)g; }
void gs_graphics_shutdown(gs_graphics_t* g) { (void)g; }
gs_graphics_info_t* gs_graphics_info() { return &g_fuzz_graphics.info; }
void gs_graphics_apply_bindings(gs_command_buffer_t* cb, gs_graphics_bind_desc_t* b) { (void)cb; (void)b; }
void gs_graphics_clear(gs_command_buffer_t* cb, gs_graphics_clear_desc_t* d) { (void)cb; (void)d; }
void gs_graphics_draw(gs_command_buffer_t* cb, gs_graphics_draw_desc_t* d) { (void)cb; (void)d; }
void gs_graphics_index_buffer_request_update(gs_command_buffer_t* cb, gs_handle(gs_graphics_index_buffer_t) h, gs_graphics_index_buffer_desc_t* d) { (void)cb; (void)h; (void)d; }
void gs_graphics_vertex_buffer_request_update(gs_command_buffer_t* cb, gs_handle(gs_graphics_vertex_buffer_t) h, gs_graphics_vertex_buffer_desc_t* d) { (void)cb; (void)h; (void)d; }
void gs_graphics_pipeline_bind(gs_command_buffer_t* cb, gs_handle(gs_graphics_pipeline_t) h) { (void)cb; (void)h; }
void gs_graphics_renderpass_begin(gs_command_buffer_t* cb, gs_handle(gs_graphics_renderpass_t) h) { (void)cb; (void)h; }
void gs_graphics_renderpass_end(gs_command_buffer_t* cb) { (void)cb; }
void gs_graphics_set_viewport(gs_command_buffer_t* cb, uint32_t x, uint32_t y, uint32_t w, uint32_t h) { (void)cb; (void)x; (void)y; (void)w; (void)h; }
void gs_graphics_set_view_scissor(gs_command_buffer_t* cb, uint32_t x, uint32_t y, uint32_t w, uint32_t h) { (void)cb; (void)x; (void)y; (void)w; (void)h; }
void gs_graphics_texture_desc_query(gs_handle(gs_graphics_texture_t) h, gs_graphics_texture_desc_t* o) { (void)h; if (o) memset(o, 0, sizeof(*o)); }
size_t gs_graphics_uniform_size_query(gs_handle(gs_graphics_uniform_t) h) { (void)h; return 0; }

static gs_t g_fuzz_gs;
void gs_fuzz_init(void)
{
    if (_gs_instance) return;
    memset(&g_fuzz_gs, 0, sizeof(g_fuzz_gs));
    g_fuzz_gs.ctx.os = gs_os_api_new();
    g_fuzz_graphics.api.texture_create = gsf_texture;
    g_fuzz_graphics.api.uniform_create = gsf_uniform;
    g_fuzz_graphics.api.shader_create = gsf_shader;
    g_fuzz_graphics.api.vertex_buffer_create = gsf_vbo;
    g_fuzz_graphics.api.index_buffer_create = gsf_ibo;
    g_fuzz_graphics.api.uniform_buffer_create = gsf_ubo;
    g_fuzz_graphics.api.storage_buffer_create = gsf_ssbo;
    g_fuzz_graphics.api.framebuffer_create = gsf_fbo;
    g_fuzz_graphics.api.renderpass_create = gsf_rp;
    g_fuzz_graphics.api.pipeline_create = gsf_pip;
    g_fuzz_graphics.api.texture_destroy = gsf_texture_destroy;
    g_fuzz_graphics.api.uniform_destroy = gsf_uniform_destroy;
    g_fuzz_graphics.api.shader_destroy = gsf_shader_destroy;
    g_fuzz_graphics.api.vertex_buffer_destroy = gsf_vbo_destroy;
    g_fuzz_graphics.api.index_buffer_destroy = gsf_ibo_destroy;
    g_fuzz_graphics.api.uniform_buffer_destroy = gsf_ubo_destroy;
    g_fuzz_graphics.api.storage_buffer_destroy = gsf_ssbo_destroy;
    g_fuzz_graphics.api.framebuffer_destroy = gsf_fbo_destroy;
    g_fuzz_graphics.api.renderpass_destroy = gsf_rp_destroy;
    g_fuzz_graphics.api.pipeline_destroy = gsf_pip_destroy;
    g_fuzz_gs.ctx.graphics = &g_fuzz_graphics;
    _gs_instance = &g_fuzz_gs;
}

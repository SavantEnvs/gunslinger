/* Known-answer functional checks of the gunslinger code the fuzz targets exercise. Prints one
 * "name: value" line per check; mayhem/test.sh compares them with mayhem/selftest.expected. */
#include "gs_fuzz_common.h"
#include <stdio.h>

static void t_lexer(void)
{
    gs_lexer_t lex = gs_lexer_c_ctor("pipeline { depth: LESS, v: 1.5 } \"str\" // c");
    printf("lexer:");
    while (lex.can_lex(&lex)) {
        gs_token_t t = lex.next_token(&lex);
        if (t.type == GS_TOKEN_UNKNOWN) break;
        printf(" %s=%.*s", gs_token_type_to_str(t.type), (int)t.len, t.text);
    }
    printf("\n");
    gs_lexer_t l2 = gs_lexer_c_ctor("a b { c }");
    bool f = gs_lexer_find_next_token_type(&l2, GS_TOKEN_LBRACE);
    gs_token_t c = l2.next_token(&l2);
    printf("lexer_find: %d %.*s %d\n", f, (int)c.len, c.text, gs_token_compare_text(&c, "c"));
}

static void t_tags(void)
{
    const char* in[] = {"Button##btn", "#!hidden##id", "plain", "a##"};
    for (int i = 0; i < 4; i++) {
        char l[32] = {0}, d[32] = {0};
        gs_gui_parse_label_tag(NULL, in[i], l, sizeof(l));
        gs_gui_parse_id_tag(NULL, in[i], d, sizeof(d), 0);
        printf("tag[%d]: label='%s' id='%s'\n", i, l, d);
    }
}

static void t_containers(void)
{
    gs_hash_table(uint32_t, uint32_t) ht = NULL;
    printf("ht_empty_exists: %d\n", (int)gs_hash_table_exists(ht, 5));
    for (uint32_t i = 0; i < 100; i++) gs_hash_table_insert(ht, i, i * 3);
    gs_hash_table_erase(ht, 10);
    uint64_t sum = 0;
    for (gs_hash_table_iter it = gs_hash_table_iter_new(ht); gs_hash_table_iter_valid(ht, it); gs_hash_table_iter_advance(ht, it))
        sum += gs_hash_table_iter_get(ht, it);
    printf("ht: size=%u get42=%u has10=%d sum=%llu\n", (unsigned)gs_hash_table_size(ht), gs_hash_table_get(ht, 42),
           (int)gs_hash_table_exists(ht, 10), (unsigned long long)sum);
    gs_hash_table_free(ht);

    gs_slot_array(uint32_t) sa = NULL;
    uint32_t a = gs_slot_array_insert(sa, 11), b = gs_slot_array_insert(sa, 22), c = gs_slot_array_insert(sa, 33);
    gs_slot_array_erase(sa, b);
    uint32_t d = gs_slot_array_insert(sa, 44);
    printf("sa: ids=%u,%u,%u,%u size=%u a=%u c=%u d=%u\n", a, b, c, d, (unsigned)gs_slot_array_size(sa),
           gs_slot_array_get(sa, a), gs_slot_array_get(sa, c), gs_slot_array_get(sa, d));
    gs_slot_array_free(sa);

    gs_pqueue(uint32_t) pq = NULL;
    printf("pq_null_empty: %d\n", (int)gs_pqueue_empty(pq));
    uint32_t vals[] = {50, 10, 40, 20, 30};
    for (int i = 0; i < 5; i++) gs_pqueue_push(pq, vals[i], (int32_t)vals[i]);
    printf("pq:");
    while (!gs_pqueue_empty(pq)) { printf(" %u", gs_pqueue_peek(pq)); gs_pqueue_pop(pq); }
    printf("\n");
    gs_pqueue_free(pq);
}

static void t_gltf(const char* path)
{
    static const gs_asset_mesh_layout_t layout[] = {
        {GS_ASSET_MESH_ATTRIBUTE_TYPE_POSITION, 0}, {GS_ASSET_MESH_ATTRIBUTE_TYPE_TEXCOORD, 0}};
    gs_asset_mesh_decl_t decl = {0};
    decl.layout = (gs_asset_mesh_layout_t*)layout;
    decl.layout_size = sizeof(layout);
    decl.index_buffer_element_size = sizeof(uint32_t);
    gs_asset_mesh_raw_data_t* m = NULL;
    uint32_t n = 0;
    bool ok = gs_util_load_gltf_data_from_file(path, &decl, &m, &n);
    printf("gltf: ok=%d meshes=%u", ok, n);
    if (ok && n) {
        printf(" prims=%u vsz=%zu isz=%zu", m[0].prim_count, m[0].vertex_sizes[0], m[0].index_sizes[0]);
        float* v = (float*)m[0].vertices[0];
        printf(" v1=(%.1f,%.1f,%.1f,%.1f,%.1f)", v[5], v[6], v[7], v[8], v[9]);
    }
    printf("\n");

    gs_gfxt_mesh_import_options_t opt = {0};
    opt.layout = (gs_gfxt_mesh_layout_t*)layout;
    opt.size = sizeof(layout);
    opt.index_buffer_element_size = sizeof(uint32_t);
    gs_gfxt_mesh_raw_data_t* g = NULL;
    n = 0;
    ok = gs_gfxt_load_gltf_data_from_file(path, &opt, &g, &n);
    printf("gfxt_gltf: ok=%d meshes=%u", ok, n);
    if (ok && n) {
        gs_gfxt_mesh_vertex_data_t* p = &g[0].primitives[0];
        printf(" prims=%u count=%u", (unsigned)gs_dyn_array_size(g[0].primitives), p->count);
    }
    printf("\n");
}

static void t_pipeline(const char* path)
{
    size_t sz = 0;
    char* s = gs_platform_read_file_contents(path, "rb", &sz);
    gs_gfxt_pipeline_t pip = gs_gfxt_pipeline_load_from_memory_ext(s, sz, "./");
    printf("pipeline: hndl=%u uniforms=%u layout=%u prim=%d\n", pip.hndl.id, (unsigned)gs_dyn_array_size(pip.ublock.uniforms),
           (unsigned)gs_dyn_array_size(pip.mesh_layout), (int)pip.desc.raster.primitive);
}

static void t_style_sheet(const char* path)
{
    size_t sz = 0;
    char* s = gs_platform_read_file_contents(path, "rb", &sz);
    gs_gui_context_t* ctx = (gs_gui_context_t*)calloc(1, sizeof(gs_gui_context_t));
    bool ok = false;
    gs_gui_style_sheet_t ss = gs_gui_style_sheet_load_from_memory(ctx, s, sz, &ok);
    printf("style_sheet: ok=%d\n", ok);
    const char* inl = "button { padding: 7; margin_left: 3; width: 120; }\nbutton:hover { height: 40; }";
    ok = false;
    ss = gs_gui_style_sheet_load_from_memory(ctx, inl, strlen(inl), &ok);
    gs_gui_style_t* b = &ss.styles[GS_GUI_ELEMENT_BUTTON][0];
    gs_gui_style_t* h = &ss.styles[GS_GUI_ELEMENT_BUTTON][1];
    printf("style_inline: ok=%d padding=%d,%d,%d,%d margin0=%d size=%d hover_h=%d\n", ok, b->padding[0], b->padding[1],
           b->padding[2], b->padding[3], b->margin[0], (int)b->size[0], (int)h->size[1]);
}

int main(int argc, char** argv)
{
    if (argc < 4) { fprintf(stderr, "usage: %s <triangle.gltf> <pipeline.sf> <style.ss>\n", argv[0]); return 2; }
    gs_fuzz_init();
    t_lexer();
    t_tags();
    t_containers();
    t_gltf(argv[1]);
    t_pipeline(argv[2]);
    t_style_sheet(argv[3]);
    return 0;
}

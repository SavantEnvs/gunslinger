/* glTF/GLB mesh loaders (bundled cgltf + gunslinger's vertex packing). The loaders take a path and
 * dispatch on its extension, so each input is written to a private temp file named .glb (input
 * starts with the GLB magic "glTF") or .gltf. Built twice: GS_FUZZ_GFXT selects the gs_gfxt.h
 * importer (gs_gfxt_load_gltf_data_from_file), otherwise gs.h's gs_util_load_gltf_data_from_file. */
#include "gs_fuzz_common.h"
#include <stdio.h>
#include <unistd.h>

static const gs_asset_mesh_layout_t k_layout[] = {
    {GS_ASSET_MESH_ATTRIBUTE_TYPE_POSITION, 0},
    {GS_ASSET_MESH_ATTRIBUTE_TYPE_NORMAL, 0},
    {GS_ASSET_MESH_ATTRIBUTE_TYPE_TANGENT, 0},
    {GS_ASSET_MESH_ATTRIBUTE_TYPE_TEXCOORD, 0},
    {GS_ASSET_MESH_ATTRIBUTE_TYPE_TEXCOORD, 1},
    {GS_ASSET_MESH_ATTRIBUTE_TYPE_COLOR, 0},
    {GS_ASSET_MESH_ATTRIBUTE_TYPE_JOINT, 0},
    {GS_ASSET_MESH_ATTRIBUTE_TYPE_WEIGHT, 0},
};

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    gs_fuzz_init();
    const char* dir = getenv("TMPDIR");
    if (!dir || !*dir) dir = "/tmp";
    int glb = size >= 4 && memcmp(data, "glTF", 4) == 0;
    char path[4096];
    snprintf(path, sizeof(path), "%s/gs_fuzz_XXXXXX%s", dir, glb ? ".glb" : ".gltf");
    int fd = mkstemps(path, glb ? 4 : 5);
    if (fd < 0) return 0;
    size_t off = 0;
    while (off < size) {
        ssize_t w = write(fd, data + off, size - off);
        if (w <= 0) break;
        off += (size_t)w;
    }
    close(fd);
    if (off == size) {
        uint32_t count = 0;
#ifdef GS_FUZZ_GFXT
        gs_gfxt_mesh_import_options_t opt = {0};
        opt.layout = (gs_gfxt_mesh_layout_t*)k_layout;
        opt.size = sizeof(k_layout);
        opt.index_buffer_element_size = sizeof(uint32_t);
        gs_gfxt_mesh_raw_data_t* meshes = NULL;
        bool ok = gs_gfxt_load_gltf_data_from_file(path, &opt, &meshes, &count);
        /* Free what the loader returned (each primitive's attribute buffers, the primitive array,
         * then the mesh array), as gs_gfxt_mesh_create does when keep_data is false. */
        if (ok && meshes) {
            for (uint32_t i = 0; i < count; ++i) {
                gs_gfxt_mesh_raw_data_t* m = &meshes[i];
                for (uint32_t p = 0; p < gs_dyn_array_size(m->primitives); ++p) {
                    gs_gfxt_mesh_vertex_data_t* v = &m->primitives[p];
                    gs_free(v->positions.data);
                    gs_free(v->normals.data);
                    gs_free(v->tangents.data);
                    for (uint32_t j = 0; j < GS_GFXT_TEX_COORD_MAX; ++j) gs_free(v->tex_coords[j].data);
                    for (uint32_t j = 0; j < GS_GFXT_COLOR_MAX; ++j) gs_free(v->colors[j].data);
                    for (uint32_t j = 0; j < GS_GFXT_JOINT_MAX; ++j) gs_free(v->joints[j].data);
                    for (uint32_t j = 0; j < GS_GFXT_WEIGHT_MAX; ++j) gs_free(v->weights[j].data);
                    for (uint32_t j = 0; j < GS_GFXT_CUSTOM_UINT_MAX; ++j) gs_free(v->custom_uint[j].data);
                    gs_free(v->indices.data);
                }
                gs_dyn_array_free(m->primitives);
            }
            gs_free(meshes);
        }
#else
        gs_asset_mesh_decl_t decl = {0};
        decl.layout = (gs_asset_mesh_layout_t*)k_layout;
        decl.layout_size = sizeof(k_layout);
        decl.index_buffer_element_size = sizeof(uint32_t);
        gs_asset_mesh_raw_data_t* meshes = NULL;
        bool ok = gs_util_load_gltf_data_from_file(path, &decl, &meshes, &count);
        /* Free what the loader returned: per mesh, each primitive's vertex/index blocks and the four
         * per-primitive arrays, then the mesh array. */
        if (ok && meshes) {
            for (uint32_t i = 0; i < count; ++i) {
                gs_asset_mesh_raw_data_t* m = &meshes[i];
                for (uint32_t p = 0; p < m->prim_count; ++p) {
                    if (m->vertices) gs_free(m->vertices[p]);
                    if (m->indices) gs_free(m->indices[p]);
                }
                gs_free(m->vertices);
                gs_free(m->indices);
                gs_free(m->vertex_sizes);
                gs_free(m->index_sizes);
            }
            gs_free(meshes);
        }
#endif
    }
    unlink(path);
    return 0;
}

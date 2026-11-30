/* gs.h container macros driven by a byte-coded op sequence: gs_hash_table, gs_slot_array, gs_pqueue,
 * gs_dyn_array. Only documented-valid API use: every get/erase is preceded by its exists check,
 * including lookups on tables that were never inserted into. */
#include "gs_fuzz_common.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    gs_hash_table(uint32_t, uint32_t) ht = NULL;
    gs_slot_array(uint32_t) sa = NULL;
    gs_pqueue(uint32_t) pq = NULL;
    gs_dyn_array(uint32_t) da = NULL;
    volatile uint32_t sink = 0;

    size_t i = 0;
    while (i + 3 <= size) {
        uint8_t op = data[i];
        uint32_t k = (uint32_t)data[i + 1] | ((uint32_t)data[i + 2] << 8);
        i += 3;
        switch (op % 16) {
            case 0: gs_hash_table_insert(ht, k, k * 7u); break;
            case 1: if (gs_hash_table_exists(ht, k)) sink += gs_hash_table_get(ht, k); break;
            case 2: if (gs_hash_table_key_exists(ht, k)) gs_hash_table_erase(ht, k); break;
            case 3: if (ht) {
                        for (gs_hash_table_iter it = gs_hash_table_iter_new(ht); gs_hash_table_iter_valid(ht, it); gs_hash_table_iter_advance(ht, it))
                            sink += gs_hash_table_iter_get(ht, it);
                    } break;
            case 4: if (ht) gs_hash_table_clear(ht); break;
            case 5: sink += gs_slot_array_insert(sa, k); break;
            case 6: if (gs_slot_array_exists(sa, k % 64)) sink += gs_slot_array_get(sa, k % 64); break;
            case 7: if (gs_slot_array_exists(sa, k % 64)) gs_slot_array_erase(sa, k % 64); break;
            case 8: if (sa) {
                        for (gs_slot_array_iter it = gs_slot_array_iter_new(sa); gs_slot_array_iter_valid(sa, it); gs_slot_array_iter_advance(sa, it))
                            sink += gs_slot_array_iter_get(sa, it);
                    } break;
            case 9: gs_slot_array_clear(sa); break;
            case 10: gs_pqueue_push(pq, k, (int32_t)(k & 0xff) - 128); break;
            case 11: if (!gs_pqueue_empty(pq)) { sink += gs_pqueue_peek(pq); gs_pqueue_pop(pq); } break;
            case 12: if (pq) gs_pqueue_clear(pq); break;
            case 13: gs_dyn_array_push(da, k); break;
            case 14: if (gs_dyn_array_size(da)) gs_dyn_array_pop(da); break;
            default: sink += gs_hash_table_size(ht) + gs_slot_array_size(sa) + (gs_pqueue_empty(pq) ? 0 : gs_pqueue_size(pq)); break;
        }
    }
    gs_hash_table_free(ht);
    gs_slot_array_free(sa);
    if (pq) gs_pqueue_free(pq);
    gs_dyn_array_free(da);
    (void)sink;
    return 0;
}

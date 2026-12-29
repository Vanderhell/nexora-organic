/* SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 */
#include "self_organizing_network.h"
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

int main(void) {
    son_context context = {0};
    union { uint64_t align; unsigned char bytes[32768]; } arena;
    const son_config config = {2u, 1u, 1u, 64u, 4u, 3u, 20u, 100u};
    const uint32_t candidates[8] = {2u, 0u, 0u, 0u, 1u, 0u, 0u, 0u};
    const uint8_t drives[2] = {0u, 1u};
    son_stats stats;
    size_t need, alignment;
    if (son_memory_requirements(&config, candidates, &need, &alignment) != SON_OK ||
        need > sizeof arena.bytes || (uintptr_t)arena.bytes % alignment != 0u) return 1;
    if (son_init(&context, arena.bytes, sizeof arena.bytes, &config, candidates) != SON_OK) return 2;
    if (son_set_state(&context, 0u, 0u) != SON_OK ||
        son_set_state(&context, 1u, 1u) != SON_OK ||
        son_step(&context, drives) != SON_OK ||
        son_get_stats(&context, &stats) != SON_OK) return 3;
    printf("network rounds=%u edges=%u\n", stats.rounds, stats.edge_count);
    return 0;
}

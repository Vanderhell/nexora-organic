/* SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 */
/* Synthetic two-community binary network; no experimental Mechanism A used. */
#include "self_organizing_network.h"
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

int main(void) {
    enum { NODES = 4 };
    son_context context = {0};
    union { uint64_t align; unsigned char bytes[32768]; } arena;
    uint32_t candidates[NODES * 4] = {0};
    const son_config config = {NODES, 2u, 1u, 96u, 4u, 3u, 20u, 200u};
    uint8_t drives[NODES] = {0u, 0u, 1u, 1u};
    son_stats stats;
    size_t need, alignment;
    for (unsigned i = 0; i < NODES; ++i)
        for (unsigned j = 0; j < NODES; ++j)
            if (i != j) candidates[i * 4u + j / 32u] |= UINT32_C(1) << (j % 32u);
    if (son_memory_requirements(&config, candidates, &need, &alignment) != SON_OK ||
        need > sizeof arena.bytes || (uintptr_t)arena.bytes % alignment != 0u) return 1;
    if (son_init(&context, arena.bytes, sizeof arena.bytes, &config, candidates) != SON_OK) return 2;
    for (unsigned round = 0; round < 20u; ++round)
        if (son_step(&context, drives) != SON_OK) return 3;
    if (son_get_stats(&context, &stats) != SON_OK) return 4;
    printf("synthetic bounded network rounds=%u isolated=%u\n",
           stats.rounds, stats.isolated_nodes);
    return 0;
}

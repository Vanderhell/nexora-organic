<!-- SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 -->

# API reference — nexora-organic

Exact declarations below are reproduced from public headers; headers are canonical. Existing C symbols are retained.

## self_organizing_network.h

`include/self_organizing_network.h` is canonical.

```c
#ifndef SELF_ORGANIZING_NETWORK_H
#define SELF_ORGANIZING_NETWORK_H
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SON_HISTORY 8u
#define SON_MAX_NODES 128u
typedef enum {
 SON_OK=0, SON_INVALID_ARGUMENT, SON_INVALID_CONFIG, SON_BAD_INPUT_BIT,
 SON_ILLEGAL_PHASE, SON_CAPACITY, SON_NO_CANDIDATE, SON_ROUND_LIMIT,
 SON_BUFFER_TOO_SMALL, SON_CORRUPT_SNAPSHOT, SON_INCOMPATIBLE_SNAPSHOT,
 SON_ARITHMETIC_OVERFLOW
} son_status;
typedef struct {
 uint16_t node_count, max_degree, min_degree;
 uint8_t initial_weight, reinforce_step, penalty_step;
 uint16_t rewire_interval;
 uint32_t max_rounds;
} son_config;
typedef struct { uint16_t destination; uint8_t weight; } son_edge;
typedef struct {
 uint16_t node_count, edge_count, isolated_nodes, scc_count;
 uint32_t rounds, rewire_attempts, insertions, replacements;
 uint64_t weighted_agreement_numerator, weighted_agreement_denominator;
} son_stats;
/* Context is caller-owned. Treat fields as private; zero initialize before son_init. */
typedef struct {
 void *arena; size_t arena_size;
 void *impl;
} son_context;

son_status son_memory_requirements(const son_config *, const uint32_t *candidate_sets,
 size_t *bytes, size_t *alignment);
son_status son_init(son_context *, void *arena, size_t arena_size, const son_config *, const uint32_t *candidate_sets);
son_status son_set_state(son_context *, uint16_t node, uint8_t state);
son_status son_set_edge(son_context *, uint16_t source, uint16_t destination, uint8_t weight);
son_status son_step(son_context *, const uint8_t *drives);
son_status son_get_state(const son_context *, uint16_t node, uint8_t *state);
son_status son_get_edges(const son_context *, uint16_t source, son_edge *edges, size_t capacity, size_t *count);
son_status son_get_stats(const son_context *, son_stats *stats);
son_status son_get_scc_count(const son_context *, uint16_t *count);
son_status son_reset(son_context *);
son_status son_export_size(const son_context *, size_t *size);
son_status son_export(const son_context *, uint8_t *buffer, size_t capacity, size_t *written);
son_status son_import(son_context *, const uint8_t *buffer, size_t size);

#ifdef __cplusplus
}
#endif
#endif

```

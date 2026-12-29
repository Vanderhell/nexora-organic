/* SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 */
#include "self_organizing_network.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define N 128u
#define ROUNDS 10000u
static int compare_clock(const void*a,const void*b){clock_t x=*(const clock_t*)a,y=*(const clock_t*)b;return (x>y)-(x<y);}
static double us(clock_t ticks){return 1000000.0*(double)ticks/CLOCKS_PER_SEC;}
int main(void){uint32_t candidates[N*4];son_config cfg={N,8,2,32,2,1,1,ROUNDS};son_context c;son_stats stats;uint8_t drives[N];size_t bytes,alignment;union{uint64_t a;uint8_t b[32768];}arena;clock_t samples[ROUNDS],begin,run_end,end;unsigned i,j;clock_t overhead=0;
#if defined(__clang__)
 const char*compiler=__clang_version__;
#elif defined(__GNUC__)
 const char*compiler=__VERSION__;
#else
 const char*compiler="unknown";
#endif
 memset(candidates,0,sizeof candidates);for(i=0;i<N;i++)for(j=0;j<N;j++)if(i!=j)candidates[i*4+j/32]|=1u<<(j%32);if(son_memory_requirements(&cfg,candidates,&bytes,&alignment)!=SON_OK||son_init(&c,arena.b,sizeof arena.b,&cfg,candidates)!=SON_OK)return 2;for(i=0;i<N;i++)drives[i]=(uint8_t)(i&1u);
 begin=clock();for(i=0;i<ROUNDS;i++){clock_t a=clock();if(son_step(&c,drives)!=SON_OK)return 3;samples[i]=clock()-a;}run_end=clock();qsort(samples,ROUNDS,sizeof samples[0],compare_clock);for(i=0;i<10000;i++){clock_t a=clock();overhead+=clock()-a;}if(son_get_stats(&c,&stats)!=SON_OK)return 4;
 {clock_t a=clock();uint16_t count;unsigned q;for(q=0;q<1000;q++)if(son_get_scc_count(&c,&count)!=SON_OK)return 5;end=clock();printf("compiler=%s nodes=%u degree=8 arena_bytes=%zu alignment=%zu rounds=%u elapsed_s=%.6f avg_us=%.3f p50_us=%.3f p95_us=%.3f p99_us=%.3f max_us=%.3f clock_call_overhead_us=%.4f scc_query_avg_us=%.3f simulated_node_events_s=%.0f rewire_interval=1 rewire_attempts=%u\n",compiler,N,bytes,alignment,ROUNDS,(double)(run_end-begin)/CLOCKS_PER_SEC,1000000.0*(double)(run_end-begin)/CLOCKS_PER_SEC/ROUNDS,us(samples[(ROUNDS-1)*50/100]),us(samples[(ROUNDS-1)*95/100]),us(samples[(ROUNDS-1)*99/100]),us(samples[ROUNDS-1]),us(overhead)/10000.0,us(end-a)/1000.0,(double)N*ROUNDS/((double)(run_end-begin)/CLOCKS_PER_SEC),stats.rewire_attempts);}
 return 0;}

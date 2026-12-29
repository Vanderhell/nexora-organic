/* SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 */
#include "self_organizing_network.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t cand[8*4]; static son_context ctx; static union { uint64_t a; unsigned char b[32768]; } arena;
static son_config cfg={8,3,0,40,7,5,3,1000000};
static uint32_t test_crc32(const uint8_t*b,size_t n){uint32_t c=0xffffffffu;size_t i;unsigned k;for(i=0;i<n;i++){c^=b[i];for(k=0;k<8;k++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);}return ~c;}
static void fix_crc(uint8_t*b,size_t n){uint32_t c=test_crc32(b,n-4);b[n-4]=(uint8_t)c;b[n-3]=(uint8_t)(c>>8);b[n-2]=(uint8_t)(c>>16);b[n-1]=(uint8_t)(c>>24);}
static void exhaustive_oracle(void);
static void semantic_boundary_checks(void);
#ifndef SON_TEST_SKIP_LONG_CAMPAIGNS
int son_run_profile_campaign(void);
#endif
static void setup(void){static int oracle_done;unsigned i,j;memset(cand,0,sizeof cand);for(i=0;i<8;i++)for(j=0;j<8;j++)if(i!=j)cand[i*4+j/32]|=1u<<(j%32);assert(son_init(&ctx,arena.b,sizeof arena.b,&cfg,cand)==SON_OK);if(!oracle_done){oracle_done=1;
#ifndef SON_TEST_SKIP_LONG_CAMPAIGNS
assert(son_run_profile_campaign()==0);
#endif
exhaustive_oracle();semantic_boundary_checks();}}
#ifndef SON_TEST_SKIP_LONG_CAMPAIGNS
static uint32_t rng(uint32_t*x){*x^=*x<<13;*x^=*x>>17;*x^=*x<<5;return *x;}
#endif
static void invalid_config_checks(void){son_config c={3,2,0,1,1,1,1,10};uint32_t sets[12]={0};size_t b,a;unsigned i,j;for(i=0;i<3;i++)for(j=0;j<3;j++)if(i!=j)sets[i*4+j/32]|=1u<<(j%32);assert(son_memory_requirements(&c,sets,&b,&a)==SON_OK);sets[0]|=1u;assert(son_memory_requirements(&c,sets,&b,&a)==SON_INVALID_CONFIG);sets[0]&=~1u;sets[0]|=1u<<7;assert(son_memory_requirements(&c,sets,&b,&a)==SON_INVALID_CONFIG);sets[0]&=~(1u<<7);sets[0]&=~(1u<<2);c.min_degree=2;assert(son_memory_requirements(&c,sets,&b,&a)==SON_INVALID_CONFIG);c.min_degree=0;c.max_degree=3;assert(son_memory_requirements(&c,sets,&b,&a)==SON_INVALID_CONFIG);sets[0]|=1u<<2;c.max_degree=2;c.min_degree=1;{son_context q;son_edge e[2];size_t count;union{uint64_t a;uint8_t b[32768];}local_arena;assert(son_init(&q,local_arena.b,sizeof local_arena.b,&c,sets)==SON_OK);assert(son_get_edges(&q,0,e,2,&count)==SON_OK&&count==1&&e[0].destination==1);assert(son_get_edges(&q,1,e,2,&count)==SON_OK&&count==1&&e[0].destination==0);}}
void son_reference_step(unsigned,unsigned*,const unsigned*,const unsigned*,const unsigned*,const unsigned*,unsigned,unsigned*);
#ifndef SON_TEST_SKIP_LONG_CAMPAIGNS
extern const uint32_t son_campaign_seeds[10];
#endif
static void exhaustive_oracle(void){invalid_config_checks();uint32_t bits[20]={0},seed=0x31415926u;son_config c={5,1,0,9,2,3,65535,20000};son_context q;union{uint64_t a;unsigned char b[32768];}mem;unsigned state[5],drive[5],dst[5]={1,0,0,0,0},weight[5]={9,0,0,0,0},degree[5]={1,0,0,0,0},next[5];uint8_t u[5],got;unsigned a,v,i,r;son_edge edge;size_t ec;for(i=0;i<5;i++)for(v=0;v<5;v++)if(i!=v)bits[i*4+v/32]|=1u<<(v%32);for(a=0;a<32;a++)for(v=0;v<32;v++){assert(son_init(&q,mem.b,sizeof mem.b,&c,bits)==SON_OK);for(i=0;i<5;i++){state[i]=(a>>i)&1u;drive[i]=(v>>i)&1u;u[i]=(uint8_t)drive[i];assert(son_set_state(&q,(uint16_t)i,(uint8_t)state[i])==SON_OK);}assert(son_set_edge(&q,0,1,9)==SON_OK);son_reference_step(5,state,drive,dst,weight,degree,1,next);assert(son_step(&q,u)==SON_OK);for(i=0;i<5;i++){assert(son_get_state(&q,(uint16_t)i,&got)==SON_OK);assert(got==next[i]);}}
 for(a=0;a<32;a++)for(v=0;v<32768;v++){assert(son_init(&q,mem.b,sizeof mem.b,&c,bits)==SON_OK);memset(state,0,sizeof state);for(i=0;i<5;i++){state[i]=(a>>i)&1u;assert(son_set_state(&q,(uint16_t)i,(uint8_t)state[i])==SON_OK);}assert(son_set_edge(&q,0,1,9)==SON_OK);weight[0]=9;for(r=0;r<3;r++){for(i=0;i<5;i++){drive[i]=(v>>(r*5+i))&1u;u[i]=(uint8_t)drive[i];}son_reference_step(5,state,drive,dst,weight,degree,1,next);assert(son_step(&q,u)==SON_OK);weight[0]=state[0]==state[1]?(weight[0]>253?255:weight[0]+2):(weight[0]<=4?1:weight[0]-3);for(i=0;i<5;i++){assert(son_get_state(&q,(uint16_t)i,&got)==SON_OK&&got==state[i]);}assert(son_get_edges(&q,0,&edge,1,&ec)==SON_OK&&ec==1&&edge.weight==weight[0]);}}
 {uint32_t c3[12]={0};son_config c2={3,2,0,11,3,2,65535,100};unsigned s0,dseq;for(i=0;i<3;i++)for(v=0;v<3;v++)if(i!=v)c3[i*4+v/32]|=1u<<(v%32);for(s0=0;s0<8;s0++)for(dseq=0;dseq<512;dseq++){unsigned dst2[6]={1,2,0,0,0,0},weights2[6]={11,11,0,0,0,0},degree2[3]={2,0,0},st2[3],dr2[3],nx2[3],rr;uint8_t in2[3],out2;son_edge edges2[2];size_t count2;assert(son_init(&q,mem.b,sizeof mem.b,&c2,c3)==SON_OK);for(i=0;i<3;i++){st2[i]=(s0>>i)&1u;assert(son_set_state(&q,(uint16_t)i,(uint8_t)st2[i])==SON_OK);}assert(son_set_edge(&q,0,1,11)==SON_OK&&son_set_edge(&q,0,2,11)==SON_OK);for(rr=0;rr<3;rr++){for(i=0;i<3;i++){dr2[i]=(dseq>>(rr*3+i))&1u;in2[i]=(uint8_t)dr2[i];}son_reference_step(3,st2,dr2,dst2,weights2,degree2,2,nx2);assert(son_step(&q,in2)==SON_OK);weights2[0]=st2[0]==st2[1]?(weights2[0]>252?255:weights2[0]+3):(weights2[0]<=2?1:weights2[0]-2);weights2[1]=st2[0]==st2[2]?(weights2[1]>252?255:weights2[1]+3):(weights2[1]<=2?1:weights2[1]-2);for(i=0;i<3;i++)assert(son_get_state(&q,(uint16_t)i,&out2)==SON_OK&&out2==st2[i]);assert(son_get_edges(&q,0,edges2,2,&count2)==SON_OK&&count2==2&&edges2[0].weight==weights2[0]&&edges2[1].weight==weights2[1]);}}}
 assert(son_init(&q,mem.b,sizeof mem.b,&c,bits)==SON_OK);memset(state,0,sizeof state);weight[0]=9;assert(son_set_edge(&q,0,1,9)==SON_OK);for(r=0;r<10000;r++){for(i=0;i<5;i++){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;drive[i]=seed&1u;u[i]=(uint8_t)drive[i];}son_reference_step(5,state,drive,dst,weight,degree,1,next);assert(son_step(&q,u)==SON_OK);weight[0]=state[0]==state[1]?(weight[0]>253?255:weight[0]+2):(weight[0]<=4?1:weight[0]-3);assert(son_get_state(&q,0,&got)==SON_OK&&got==next[0]);assert(son_get_edges(&q,0,&edge,1,&ec)==SON_OK&&ec==1&&edge.weight==weight[0]);}}
static void semantic_boundary_checks(void){uint8_t d[8]={0},s;son_edge e[4];size_t n;assert(son_reset(&ctx)==SON_OK);assert(son_set_edge(&ctx,0,1,10)==SON_OK);assert(son_set_edge(&ctx,1,2,10)==SON_OK);assert(son_set_state(&ctx,1,1)==SON_OK);assert(son_step(&ctx,d)==SON_OK);assert(son_get_state(&ctx,0,&s)==SON_OK&&s==1);assert(son_get_state(&ctx,1,&s)==SON_OK&&s==0);assert(son_reset(&ctx)==SON_OK);assert(son_set_edge(&ctx,0,1,10)==SON_OK);assert(son_set_edge(&ctx,0,2,10)==SON_OK);assert(son_set_state(&ctx,1,1)==SON_OK);d[0]=1;assert(son_step(&ctx,d)==SON_OK);assert(son_get_state(&ctx,0,&s)==SON_OK&&s==1);assert(son_reset(&ctx)==SON_OK);assert(son_set_edge(&ctx,0,1,255)==SON_OK);assert(son_set_state(&ctx,1,1)==SON_OK);d[1]=1;assert(son_step(&ctx,d)==SON_OK);assert(son_get_edges(&ctx,0,e,4,&n)==SON_OK&&n==1&&e[0].weight==255);assert(son_reset(&ctx)==SON_OK);assert(son_set_edge(&ctx,0,1,1)==SON_OK);memset(d,0,sizeof d);d[1]=1;assert(son_step(&ctx,d)==SON_OK);assert(son_get_edges(&ctx,0,e,4,&n)==SON_OK&&n==1&&e[0].weight==1);assert(son_reset(&ctx)==SON_OK);d[3]=1;assert(son_step(&ctx,d)==SON_OK);assert(son_get_state(&ctx,3,&s)==SON_OK&&s==1);assert(son_reset(&ctx)==SON_OK);}
int main(void){size_t z,w,n;son_stats st;son_edge e[8];uint8_t d[8],s;unsigned r;
#ifndef SON_TEST_SKIP_LONG_CAMPAIGNS
unsigned i;
#endif
uint8_t snap[8192],snap2[8192];setup();assert(son_set_state(&ctx,0,2)==SON_BAD_INPUT_BIT);assert(son_set_edge(&ctx,0,0,1)==SON_NO_CANDIDATE);assert(son_set_edge(&ctx,0,1,255)==SON_OK);assert(son_set_edge(&ctx,0,1,17)==SON_OK);assert(son_set_edge(&ctx,0,2,1)==SON_OK);assert(son_set_edge(&ctx,0,3,1)==SON_OK);assert(son_set_edge(&ctx,0,4,1)==SON_CAPACITY);assert(son_set_state(&ctx,1,1)==SON_OK);assert(son_set_state(&ctx,2,0)==SON_OK);memset(d,0,sizeof d);d[0]=2;assert(son_step(&ctx,d)==SON_BAD_INPUT_BIT);assert(son_get_stats(&ctx,&st)==SON_OK&&st.rounds==0);d[0]=1;assert(son_step(&ctx,d)==SON_OK);assert(son_get_state(&ctx,0,&s)==SON_OK&&s==1);assert(son_set_state(&ctx,0,0)==SON_ILLEGAL_PHASE);assert(son_set_edge(&ctx,0,1,1)==SON_ILLEGAL_PHASE);assert(son_get_edges(&ctx,0,e,8,&n)==SON_OK&&n==3&&e[0].destination==1&&e[0].weight==12);assert(son_get_edges(&ctx,0,e,2,&n)==SON_BUFFER_TOO_SMALL&&n==3);assert(son_get_stats(&ctx,&st)==SON_OK&&st.rounds==1&&st.edge_count==3);
 assert(son_export_size(&ctx,&z)==SON_OK);assert(son_export(&ctx,snap,sizeof snap,&w)==SON_OK);assert(z==w);assert(son_export(&ctx,snap,w-1,&n)==SON_BUFFER_TOO_SMALL&&n==w);assert(son_import(&ctx,snap,w)==SON_OK);{size_t byte;for(byte=0;byte<w;byte++){memcpy(snap2,snap,w);snap2[byte]^=1;assert(son_import(&ctx,snap2,w)!=SON_OK);}}
 memcpy(snap2,snap,w);snap2[0]='X';assert(son_import(&ctx,snap2,w)==SON_INCOMPATIBLE_SNAPSHOT);
 memcpy(snap2,snap,w);snap2[38]|=1u;fix_crc(snap2,w);assert(son_import(&ctx,snap2,w)==SON_CORRUPT_SNAPSHOT);
 memcpy(snap2,snap,w);snap2[38+17*8+7]^=1u;fix_crc(snap2,w);assert(son_import(&ctx,snap2,w)==SON_CORRUPT_SNAPSHOT);
 memcpy(snap2,snap,w);snap2[27]=1;fix_crc(snap2,w);assert(son_import(&ctx,snap2,w)==SON_CORRUPT_SNAPSHOT);
 memcpy(snap2,snap,w);snap2[23]=0xff;snap2[24]=0xff;snap2[25]=0xff;snap2[26]=0xff;fix_crc(snap2,w);assert(son_import(&ctx,snap2,w)==SON_CORRUPT_SNAPSHOT);
 assert(son_export(&ctx,snap2,sizeof snap2,&n)==SON_OK&&n==w&&!memcmp(snap,snap2,w));assert(son_get_stats(&ctx,&st)==SON_OK&&st.rounds==1);assert(son_reset(&ctx)==SON_OK);assert(son_get_stats(&ctx,&st)==SON_OK&&st.rounds==0&&st.edge_count==0);
 setup();memset(d,0,sizeof d);for(r=0;r<8;r++)assert(son_step(&ctx,d)==SON_OK);assert(son_get_stats(&ctx,&st)==SON_OK&&st.rewire_attempts==0);assert(son_step(&ctx,d)==SON_OK);assert(son_get_stats(&ctx,&st)==SON_OK&&st.rewire_attempts==8&&st.insertions==8);assert(son_get_edges(&ctx,0,e,8,&n)==SON_OK&&n==1&&e[0].destination==1);
 #ifndef SON_TEST_SKIP_LONG_CAMPAIGNS
for(i=0;i<10;i++){uint32_t seed=son_campaign_seeds[i];setup();for(r=0;r<100000;r++){unsigned k;for(k=0;k<8;k++)d[k]=(uint8_t)(rng(&seed)&1);assert(son_step(&ctx,d)==SON_OK);}assert(son_get_stats(&ctx,&st)==SON_OK&&st.rounds==100000);assert(son_export(&ctx,snap,sizeof snap,&w)==SON_OK);{size_t cut;for(cut=0;cut<w;cut++)assert(son_import(&ctx,snap,cut)!=SON_OK);}snap[w-1]^=1;assert(son_import(&ctx,snap,w)==SON_CORRUPT_SNAPSHOT);}
#endif
#ifdef SON_TEST_SKIP_LONG_CAMPAIGNS
 puts("SON-007 production regression passed; historical campaigns skipped");
#else
 puts("SON-007 core checks passed (1,000,000 rounds; 10 fixed seeds)");
#endif
 return 0;}

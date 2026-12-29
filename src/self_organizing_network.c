/* SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 */
#include "self_organizing_network.h"
#include <limits.h>
#include <string.h>

typedef struct {
 son_config cfg; uint32_t cand[SON_MAX_NODES][4];
 uint8_t state[SON_MAX_NODES], hist[SON_MAX_NODES][SON_HISTORY];
 son_edge edges[SON_MAX_NODES][8]; uint8_t degree[SON_MAX_NODES];
 uint8_t next[SON_MAX_NODES]; uint8_t started, hcount, hhead;
 uint32_t rounds, attempts, insertions, replacements;
 uint8_t scc_seen[SON_MAX_NODES]; uint16_t scc_stack[SON_MAX_NODES], scc_frame[SON_MAX_NODES], scc_order[SON_MAX_NODES];
} son_impl;
static son_impl *I(const son_context *c) { return c ? (son_impl *)c->impl : NULL; }
static int valid(const son_impl *p) { return p && p->cfg.node_count>=2 && p->cfg.node_count<=128; }
static int has(const son_impl *p,unsigned i,unsigned j) { return (p->cand[i][j/32]>>(j%32))&1u; }
static size_t align_up(size_t x,size_t a) { return (x+a-1u)&~(a-1u); }
son_status son_memory_requirements(const son_config *c,const uint32_t *sets,size_t *bytes,size_t *alignment) {
 unsigned i,j; if(!c||!sets||!bytes||!alignment) return SON_INVALID_ARGUMENT;
 if(c->node_count<2||c->node_count>128||c->max_degree<1||c->max_degree>8||c->max_degree>=c->node_count||c->min_degree>c->max_degree||!c->initial_weight||!c->reinforce_step||!c->penalty_step||!c->rewire_interval||!c->max_rounds||c->max_rounds>1000000) return SON_INVALID_CONFIG;
 for(i=0;i<c->node_count;i++) { unsigned n=0; for(j=0;j<128;j++) if((sets[i*4+j/32]>>(j%32))&1u) { if(j>=c->node_count||j==i) return SON_INVALID_CONFIG; n++; } if(!n||n<c->min_degree) return SON_INVALID_CONFIG; }
 *bytes=align_up(sizeof(son_impl),_Alignof(son_impl)); *alignment=_Alignof(son_impl); return SON_OK;
}
static void sortrow(son_impl *p,unsigned i) { unsigned a,b; for(a=1;a<p->degree[i];a++){son_edge x=p->edges[i][a]; b=a; while(b&&p->edges[i][b-1].destination>x.destination){p->edges[i][b]=p->edges[i][b-1];b--;}p->edges[i][b]=x;} }
son_status son_init(son_context *c,void *arena,size_t n,const son_config *cfg,const uint32_t *sets) {
 size_t need,al; son_status s; unsigned i,j; son_impl *p;
 if(!c||!arena) return SON_INVALID_ARGUMENT;
 s=son_memory_requirements(cfg,sets,&need,&al); if(s) return s;
 if((uintptr_t)arena%al) return SON_INVALID_ARGUMENT;
 if(n<need) return SON_BUFFER_TOO_SMALL;
 p=(son_impl*)arena; memset(p,0,sizeof(*p)); p->cfg=*cfg; memcpy(p->cand,sets,(size_t)cfg->node_count*4*sizeof(uint32_t));
 for(i=0;i<cfg->node_count;i++) for(j=0;j<cfg->node_count&&p->degree[i]<cfg->min_degree;j++) if(has(p,i,j)) p->edges[i][p->degree[i]++]=(son_edge){(uint16_t)j,cfg->initial_weight};
 c->arena=arena;c->arena_size=n;c->impl=p; return SON_OK;
}
son_status son_set_state(son_context*c,uint16_t n,uint8_t s){son_impl*p=I(c);if(!valid(p)||n>=p->cfg.node_count)return SON_INVALID_ARGUMENT;if(s>1)return SON_BAD_INPUT_BIT;if(p->started)return SON_ILLEGAL_PHASE;p->state[n]=s;return SON_OK;}
son_status son_set_edge(son_context*c,uint16_t i,uint16_t j,uint8_t w){son_impl*p=I(c);unsigned k;if(!valid(p)||i>=p->cfg.node_count||j>=p->cfg.node_count||!w)return SON_INVALID_ARGUMENT;if(p->started)return SON_ILLEGAL_PHASE;if(i==j||!has(p,i,j))return SON_NO_CANDIDATE;for(k=0;k<p->degree[i];k++)if(p->edges[i][k].destination==j){p->edges[i][k].weight=w;return SON_OK;}if(p->degree[i]>=p->cfg.max_degree)return SON_CAPACITY;p->edges[i][p->degree[i]++]=(son_edge){j,w};sortrow(p,i);return SON_OK;}
static unsigned agreement(const son_impl*p,unsigned i,unsigned j){unsigned k,n=0;for(k=0;k<p->hcount;k++){unsigned idx=(p->hhead+SON_HISTORY-p->hcount+1+k)%SON_HISTORY;if(p->hist[i][idx]==p->hist[j][idx])n++;}return n;}
son_status son_step(son_context*c,const uint8_t*d){son_impl*p=I(c);unsigned i,j;if(!valid(p)||!d)return SON_INVALID_ARGUMENT;if(p->rounds>=p->cfg.max_rounds)return SON_ROUND_LIMIT;for(i=0;i<p->cfg.node_count;i++)if(d[i]>1)return SON_BAD_INPUT_BIT;
 for(i=0;i<p->cfg.node_count;i++){unsigned total=0,pos=0;for(j=0;j<p->degree[i];j++){son_edge e=p->edges[i][j];total+=e.weight;if(p->state[e.destination])pos+=e.weight;}p->next[i]=!total?d[i]:(2u*pos>total?1u:(2u*pos<total?0u:d[i]));}
 p->started=1;p->rounds++;p->hhead=(uint8_t)((p->hhead+1)%SON_HISTORY);for(i=0;i<p->cfg.node_count;i++){p->state[i]=p->next[i];p->hist[i][p->hhead]=p->state[i];}
 if(p->hcount<SON_HISTORY)p->hcount++;
 for(i=0;i<p->cfg.node_count;i++)for(j=0;j<p->degree[i];j++){son_edge*e=&p->edges[i][j];if(p->state[i]==p->state[e->destination])e->weight=(uint8_t)(e->weight>255-p->cfg.reinforce_step?255:e->weight+p->cfg.reinforce_step);else e->weight=(uint8_t)(e->weight<=1+p->cfg.penalty_step?1:e->weight-p->cfg.penalty_step);}
 if(p->rounds%p->cfg.rewire_interval==0&&p->hcount==SON_HISTORY){for(i=0;i<p->cfg.node_count;i++){int best=-1,weak=-1;unsigned ba=0,wa=256; if(p->attempts<UINT32_MAX)p->attempts++;for(j=0;j<p->cfg.node_count;j++)if(has(p,i,j)){unsigned k;int linked=0;for(k=0;k<p->degree[i];k++)if(p->edges[i][k].destination==j)linked=1;if(!linked){unsigned a=agreement(p,i,j);if(a>ba||(a==ba&&(int)j<best)){ba=a;best=(int)j;}}}
 if(best<0||ba<5) continue;
 wa=256;for(j=0;j<p->degree[i];j++)if(p->edges[i][j].weight<wa||(p->edges[i][j].weight==wa&&(weak<0||p->edges[i][j].destination>p->edges[i][weak].destination))){wa=p->edges[i][j].weight;weak=(int)j;}
 if(p->degree[i]<p->cfg.max_degree && (weak<0||p->degree[i]<=p->cfg.min_degree)){p->edges[i][p->degree[i]++]=(son_edge){(uint16_t)best,p->cfg.initial_weight};if(p->insertions<UINT32_MAX)p->insertions++;sortrow(p,i);}else if(weak>=0&&p->degree[i]>p->cfg.min_degree&&ba>agreement(p,i,p->edges[i][weak].destination)){p->edges[i][weak]=(son_edge){(uint16_t)best,p->cfg.initial_weight};if(p->replacements<UINT32_MAX)p->replacements++;sortrow(p,i);}}
 }
 return SON_OK;}
son_status son_get_state(const son_context*c,uint16_t n,uint8_t*s){son_impl*p=I(c);if(!valid(p)||!s||n>=p->cfg.node_count)return SON_INVALID_ARGUMENT;*s=p->state[n];return SON_OK;}
son_status son_get_edges(const son_context*c,uint16_t i,son_edge*e,size_t cap,size_t*count){son_impl*p=I(c);if(!valid(p)||!count||i>=p->cfg.node_count)return SON_INVALID_ARGUMENT;*count=p->degree[i];if(cap<p->degree[i])return SON_BUFFER_TOO_SMALL;if(p->degree[i]&&!e)return SON_INVALID_ARGUMENT;memcpy(e,p->edges[i],p->degree[i]*sizeof(*e));return SON_OK;}
static unsigned scc(son_impl*p){unsigned on=0,cc=0,i;memset(p->scc_seen,0,sizeof p->scc_seen);for(i=0;i<p->cfg.node_count;i++)if(!p->scc_seen[i]){unsigned top=0;p->scc_stack[top]=(uint16_t)i;p->scc_frame[top++]=0;p->scc_seen[i]=1;while(top){unsigned v=p->scc_stack[top-1],k=p->scc_frame[top-1];if(k<p->degree[v]){unsigned w=p->edges[v][k].destination;p->scc_frame[top-1]++;if(!p->scc_seen[w]){p->scc_seen[w]=1;p->scc_stack[top]=(uint16_t)w;p->scc_frame[top++]=0;}}else{p->scc_order[on++]=(uint16_t)v;top--;}}}memset(p->scc_seen,0,sizeof p->scc_seen);while(on){unsigned root=p->scc_order[--on],top=0;if(p->scc_seen[root])continue;cc++;p->scc_stack[top++]=(uint16_t)root;p->scc_seen[root]=1;while(top){unsigned v=p->scc_stack[--top],u,k;for(u=0;u<p->cfg.node_count;u++)if(!p->scc_seen[u])for(k=0;k<p->degree[u];k++)if(p->edges[u][k].destination==v){p->scc_seen[u]=1;p->scc_stack[top++]=(uint16_t)u;break;}}}return cc;}
son_status son_get_stats(const son_context*c,son_stats*s){son_impl*p=I(c);unsigned i,j;uint64_t num=0,den=0;if(!valid(p)||!s)return SON_INVALID_ARGUMENT;memset(s,0,sizeof(*s));s->node_count=p->cfg.node_count;s->rounds=p->rounds;s->rewire_attempts=p->attempts;s->insertions=p->insertions;s->replacements=p->replacements;for(i=0;i<p->cfg.node_count;i++){if(!p->degree[i])s->isolated_nodes++;s->edge_count+=p->degree[i];for(j=0;j<p->degree[i];j++){son_edge e=p->edges[i][j];den+=e.weight;if(p->state[i]==p->state[e.destination])num+=e.weight;}}s->weighted_agreement_numerator=num;s->weighted_agreement_denominator=den;s->scc_count=(uint16_t)scc(p);return SON_OK;}
son_status son_get_scc_count(const son_context*c,uint16_t*n){son_stats s;son_status r;if(!n)return SON_INVALID_ARGUMENT;r=son_get_stats(c,&s);if(!r)*n=s.scc_count;return r;}
son_status son_reset(son_context*c){son_impl*p=I(c);unsigned i,j;if(!valid(p))return SON_INVALID_ARGUMENT;for(i=0;i<p->cfg.node_count;i++){p->state[i]=0;p->degree[i]=0;memset(p->hist[i],0,sizeof p->hist[i]);memset(p->edges[i],0,sizeof p->edges[i]);for(j=0;j<p->cfg.node_count&&p->degree[i]<p->cfg.min_degree;j++)if(has(p,i,j))p->edges[i][p->degree[i]++]=(son_edge){(uint16_t)j,p->cfg.initial_weight};}memset(p->next,0,sizeof p->next);p->started=0;p->hcount=0;p->hhead=0;p->rounds=0;p->attempts=0;p->insertions=0;p->replacements=0;return SON_OK;}
static uint32_t crc32(const uint8_t*b,size_t n){uint32_t c=0xffffffffu;size_t i;unsigned k;for(i=0;i<n;i++){c^=b[i];for(k=0;k<8;k++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);}return ~c;}
static void put16(uint8_t*b,size_t*p,uint16_t v){b[(*p)++]=(uint8_t)v;b[(*p)++]=(uint8_t)(v>>8);}static void put32(uint8_t*b,size_t*p,uint32_t v){unsigned k;for(k=0;k<4;k++)b[(*p)++]=(uint8_t)(v>>(8*k));}
son_status son_export_size(const son_context*c,size_t*n){son_impl*p=I(c);unsigned i;size_t edges=0;if(!valid(p)||!n)return SON_INVALID_ARGUMENT;for(i=0;i<p->cfg.node_count;i++)edges+=p->degree[i];*n=42+(size_t)p->cfg.node_count*26+edges*3;return SON_OK;}
son_status son_export(const son_context*c,uint8_t*b,size_t cap,size_t*out){son_impl*p=I(c);size_t need,k=0;unsigned i,j;son_status r=son_export_size(c,&need);if(r)return r;if(!b||!out)return SON_INVALID_ARGUMENT;*out=need;if(cap<need)return SON_BUFFER_TOO_SMALL;memcpy(b,"SON1",4);k=4;put16(b,&k,p->cfg.node_count);put16(b,&k,p->cfg.max_degree);put16(b,&k,p->cfg.min_degree);b[k++]=p->cfg.initial_weight;b[k++]=p->cfg.reinforce_step;b[k++]=p->cfg.penalty_step;put16(b,&k,p->cfg.rewire_interval);put32(b,&k,p->cfg.max_rounds);put32(b,&k,p->rounds);put32(b,&k,p->attempts);put32(b,&k,p->insertions);put32(b,&k,p->replacements);b[k++]=p->started;b[k++]=p->hcount;b[k++]=7;for(i=0;i<p->cfg.node_count;i++)for(j=0;j<4;j++)put32(b,&k,p->cand[i][j]);for(i=0;i<p->cfg.node_count;i++)b[k++]=p->state[i];for(i=0;i<p->cfg.node_count;i++)for(j=0;j<SON_HISTORY;j++){unsigned start=8u-(unsigned)p->hcount;unsigned pos=j>=start?j-start:0;unsigned idx=(p->hhead+SON_HISTORY-p->hcount+1+pos)%SON_HISTORY;b[k++]=j>=start?p->hist[i][idx]:0;}for(i=0;i<p->cfg.node_count;i++){b[k++]=p->degree[i];for(j=0;j<p->degree[i];j++){put16(b,&k,p->edges[i][j].destination);b[k++]=p->edges[i][j].weight;}}put32(b,&k,crc32(b,k));*out=k;return SON_OK;}
static uint16_t get16(const uint8_t*b,size_t*p){uint16_t v=(uint16_t)b[*p]|(uint16_t)((uint16_t)b[*p+1]<<8);*p+=2;return v;}static uint32_t get32(const uint8_t*b,size_t*p){uint32_t v=0;unsigned k;for(k=0;k<4;k++)v|=(uint32_t)b[(*p)++]<<(8*k);return v;}
static uint32_t read32le(const uint8_t*b,size_t k){return (uint32_t)b[k]|((uint32_t)b[k+1]<<8)|((uint32_t)b[k+2]<<16)|((uint32_t)b[k+3]<<24);}
son_status son_import(son_context*c,const uint8_t*b,size_t n){
 son_impl*p=I(c);son_config cfg;size_t k=4,candoff,stateoff,histoff,pos;uint32_t rounds,attempts,insertions,replacements,crc;uint8_t started,hcount,hhead;unsigned i,j;
 if(!valid(p)||!b)return SON_INVALID_ARGUMENT;
 if(n<42)return SON_CORRUPT_SNAPSHOT;
 if(memcmp(b,"SON1",4))return SON_INCOMPATIBLE_SNAPSHOT;
 crc=read32le(b,n-4);if(crc32(b,n-4)!=crc)return SON_CORRUPT_SNAPSHOT;
 cfg.node_count=get16(b,&k);cfg.max_degree=get16(b,&k);cfg.min_degree=get16(b,&k);cfg.initial_weight=b[k++];cfg.reinforce_step=b[k++];cfg.penalty_step=b[k++];cfg.rewire_interval=get16(b,&k);cfg.max_rounds=get32(b,&k);
 if(cfg.node_count<2||cfg.node_count>128||cfg.max_degree<1||cfg.max_degree>8||cfg.max_degree>=cfg.node_count||cfg.min_degree>cfg.max_degree||!cfg.initial_weight||!cfg.reinforce_step||!cfg.penalty_step||!cfg.rewire_interval||!cfg.max_rounds||cfg.max_rounds>1000000)return SON_CORRUPT_SNAPSHOT;
 if(n<42+(size_t)cfg.node_count*26)return SON_CORRUPT_SNAPSHOT;
 rounds=get32(b,&k);attempts=get32(b,&k);insertions=get32(b,&k);replacements=get32(b,&k);started=b[k++];hcount=b[k++];hhead=b[k++];
 {uint64_t first=(8u+(uint64_t)cfg.rewire_interval-1u)/cfg.rewire_interval;uint64_t ticks=rounds/cfg.rewire_interval;uint64_t expected=ticks>=first?(ticks-first+1u)*cfg.node_count:0u;if(rounds>cfg.max_rounds||started>1||hcount>8||hhead!=7||started!=(rounds!=0)||hcount!=(rounds<8?rounds:8)||attempts!=expected||(uint64_t)insertions+replacements>attempts)return SON_CORRUPT_SNAPSHOT;}
 candoff=k;stateoff=candoff+(size_t)cfg.node_count*16;histoff=stateoff+cfg.node_count;pos=histoff+(size_t)cfg.node_count*8;
 for(i=0;i<cfg.node_count;i++){unsigned count=0;for(j=0;j<128;j++){uint32_t word=read32le(b,candoff+(size_t)i*16+(j/32)*4);if((word>>(j%32))&1u){if(j>=cfg.node_count||j==i)return SON_CORRUPT_SNAPSHOT;count++;}}if(!count||count<cfg.min_degree)return SON_CORRUPT_SNAPSHOT;}
 for(i=0;i<cfg.node_count;i++)if(b[stateoff+i]>1)return SON_CORRUPT_SNAPSHOT;
 for(i=0;i<cfg.node_count;i++)for(j=0;j<8;j++){unsigned start=8u-hcount;uint8_t x=b[histoff+(size_t)i*8+j];if(x>1||(j<start&&x!=0))return SON_CORRUPT_SNAPSHOT;if(hcount&&j==7&&x!=b[stateoff+i])return SON_CORRUPT_SNAPSHOT;}
 for(i=0;i<cfg.node_count;i++){unsigned degree;if(pos>=n-4)return SON_CORRUPT_SNAPSHOT;degree=b[pos++];if(degree>cfg.max_degree||degree<cfg.min_degree)return SON_CORRUPT_SNAPSHOT;for(j=0;j<degree;j++){unsigned d;uint32_t word;if(pos+3>n-4)return SON_CORRUPT_SNAPSHOT;d=(unsigned)b[pos]|((unsigned)b[pos+1]<<8);if(d>=cfg.node_count||d==i||!b[pos+2]||(j&&d<=((unsigned)b[pos-3]|((unsigned)b[pos-2]<<8))))return SON_CORRUPT_SNAPSHOT;word=read32le(b,candoff+(size_t)i*16+(d/32)*4);if(!((word>>(d%32))&1u))return SON_CORRUPT_SNAPSHOT;pos+=3;}}
 if(pos+4!=n)return SON_CORRUPT_SNAPSHOT;
 /* All possible failures are checked above; now commit the validated snapshot. */
 memset(p,0,sizeof(*p));p->cfg=cfg;p->rounds=rounds;p->attempts=attempts;p->insertions=insertions;p->replacements=replacements;p->started=started;p->hcount=hcount;p->hhead=hhead;
 for(i=0;i<cfg.node_count;i++){for(j=0;j<4;j++)p->cand[i][j]=read32le(b,candoff+(size_t)i*16+j*4);p->state[i]=b[stateoff+i];for(j=0;j<8;j++)p->hist[i][j]=b[histoff+(size_t)i*8+j];}
 pos=histoff+(size_t)cfg.node_count*8;for(i=0;i<cfg.node_count;i++){p->degree[i]=b[pos++];for(j=0;j<p->degree[i];j++){p->edges[i][j].destination=(uint16_t)((unsigned)b[pos]|((unsigned)b[pos+1]<<8));p->edges[i][j].weight=b[pos+2];pos+=3;}}
 return SON_OK;
}

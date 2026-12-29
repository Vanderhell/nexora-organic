/* SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 */
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "self_organizing_network.h"

/* Leakage-free, caller-bounded model of experimental Mechanism A. */
#define NN 256
#define DD 16
#define HH 8
#define STEPS 1200
#define SEEDS 20
typedef struct { uint16_t to; uint8_t w; } edge;
typedef struct {
 unsigned n,d,round,head,count,degree[NN],rewires;
 uint8_t x[NN][HH], observed[NN], initial_state[NN];
 edge e[NN][DD]; uint32_t rng;
 uint64_t candidate_checks;
} model;
typedef enum { FROZEN, ADAPTIVE_A, RANDOM_EDIT, ONLINE_CORR, STREAM_TOPD, PRODUCTION } mode;
static const uint32_t seeds[SEEDS]={1,7,19,73,313,2027,0x12345678,0x9abcdef0,0xdeadbeef,0x51f15eed,11,29,101,509,4099,0x31415926,0x27182818,0xc001d00d,0x8badf00d,0x6a09e667};
static uint32_t rnd(uint32_t *s){*s^=*s<<13;*s^=*s>>17;*s^=*s<<5;return *s;}
static unsigned at(const model*m,unsigned node,unsigned age){return m->x[node][(m->head+HH-age)%HH];}
static int has(const model*m,unsigned i,unsigned j);
static int has(const model*m,unsigned i,unsigned j){unsigned k;for(k=0;k<m->degree[i];k++)if(m->e[i][k].to==j)return 1;return 0;}
static unsigned pair_score(const model*m,unsigned i,unsigned j){unsigned k,z=0;for(k=0;k<m->count;k++){unsigned a=at(m,i,k),b=at(m,j,k);if(a<=1u&&b<=1u)z+=(unsigned)(a==b);}return z;}
static void init(model*m,unsigned n,unsigned d,uint32_t seed,unsigned topology){unsigned i,j;uint32_t srng=seed^UINT32_C(0x85ebca6b);memset(m,0,sizeof *m);m->n=n;m->d=d;m->rng=seed?seed:1;for(i=0;i<n;i++){m->initial_state[i]=(uint8_t)(rnd(&srng)&1u);if(topology==2){m->e[i][m->degree[i]++]=(edge){(uint16_t)((i+1u)%n),96};if(m->degree[i]<d&&d>1)m->e[i][m->degree[i]++]=(edge){(uint16_t)((i+n-1u)%n),96};}else while(m->degree[i]<d){j=rnd(&m->rng)%n;if(j!=i&&!has(m,i,j))m->e[i][m->degree[i]++]=(edge){(uint16_t)j,96};}}
 for(i=0;i<n;i++)for(j=1;j<m->degree[i];j++){edge q=m->e[i][j];unsigned k=j;while(k&&m->e[i][k-1].to>q.to){m->e[i][k]=m->e[i][k-1];k--;}m->e[i][k]=q;}}
static unsigned group_of(unsigned node,unsigned n,unsigned switched){unsigned groups=n/4u,g=node/4u;return switched?(node*3u)%groups:g;}
static void observations(unsigned n,unsigned t,unsigned workload,uint32_t *rng,uint8_t *x){unsigned i,g;static uint8_t latent[NN/4];if(t==0u||t==400u||t==700u)memset(latent,0,sizeof latent);for(g=0;g<n/4;g++){if(workload==2)latent[g]=(uint8_t)(((t/7u)+g)&1u);else if(workload==3){if(t==0u||t==400u||t==700u)latent[g]=(uint8_t)(rnd(&rng[g])>>31);else if((rnd(&rng[g])%20u)==0u)latent[g]^=1u;}else if(t==0u||t==400u||t==700u)latent[g]=(uint8_t)(rnd(&rng[g])>>31);else if((rnd(&rng[g])%20u)==0u)latent[g]^=1u;}for(i=0;i<n;i++){g=group_of(i,n,workload==3&&t>=700u);if(workload==1)x[i]=(uint8_t)(rnd(&rng[i])>>31);else if(workload==4)x[i]=(uint8_t)(latent[g]^(rnd(&rng[i])%5u==0));else x[i]=latent[g];}}
static void predict(const model*m,uint8_t*p){unsigned i,k;for(i=0;i<m->n;i++){unsigned ones=0,total=0,last=at(m,i,0);for(k=0;k<m->degree[i];k++){unsigned j=m->e[i][k].to,v=at(m,j,0);if(v<=1u){ones+=v;total++;}}p[i]=(uint8_t)(total?((ones*2u==total)?(last<=1u?last:0u):(ones*2u>total)):((last<=1u)?last:0u));}}
static unsigned choose_and_edit(model*m,mode which,unsigned budget){unsigned i,j,changed=0;for(i=0;i<m->n;i++){int best=-1,weak=-1;unsigned bs=0,ws=UINT32_MAX,ss;for(j=0;j<m->n;j++)if(j!=i){m->candidate_checks++;if(has(m,i,j))continue;ss=pair_score(m,i,j);if(ss>bs||(ss==bs&&(best<0||j<(unsigned)best))){bs=ss;best=(int)j;}}
 if(which==RANDOM_EDIT){if(changed>=budget||best<0)continue;best=(int)(rnd(&m->rng)%m->n);while((unsigned)best==i||has(m,i,(unsigned)best))best=(best+1)%(int)m->n;}
 if(best<0||changed>=budget)continue;
 if(m->degree[i]<m->d){m->e[i][m->degree[i]++]=(edge){(uint16_t)best,96};changed++;}
 else {for(j=0;j<m->degree[i];j++){unsigned q=which==ADAPTIVE_A?m->e[i][j].w:pair_score(m,i,m->e[i][j].to);if(q<ws||(q==ws&&(weak<0||m->e[i][j].to>m->e[i][weak].to))){ws=q;weak=(int)j;}}
 if(weak>=0&&(which==RANDOM_EDIT||(which==ADAPTIVE_A?bs>=5u&&bs>pair_score(m,i,m->e[i][weak].to):bs>ws))){m->e[i][weak]=(edge){(uint16_t)best,96};changed++;}}
 }
 for(i=0;i<m->n;i++){for(j=1;j<m->degree[i];j++){edge q=m->e[i][j];unsigned k=j;while(k&&m->e[i][k-1].to>q.to){m->e[i][k]=m->e[i][k-1];k--;}m->e[i][k]=q;}}
 m->rewires+=changed;return changed;}
static unsigned streaming_topd(model*m){unsigned i,j,k,changed=0;for(i=0;i<m->n;i++){uint8_t used[NN]={0};edge selected[DD];unsigned count=0;for(k=0;k<m->d;k++){int best=-1;unsigned bs=0;for(j=0;j<m->n;j++)if(j!=i&&!used[j]){unsigned q;m->candidate_checks++;q=pair_score(m,i,j);if(q>bs||(q==bs&&(best<0||j<(unsigned)best))){bs=q;best=(int)j;}}if(best>=0){used[(unsigned)best]=1;selected[count++]=(edge){(uint16_t)best,96};}}for(j=0;j<m->degree[i];j++){unsigned z;for(z=0;z<count;z++)if(m->e[i][j].to==selected[z].to)break;if(z==count)changed++;}for(j=0;j<count;j++){unsigned z;for(z=0;z<m->degree[i];z++)if(m->e[i][z].to==selected[j].to)break;if(z==m->degree[i])changed++;}m->degree[i]=count;memcpy(m->e[i],selected,count*sizeof(selected[0]));for(j=1;j<count;j++){edge e=m->e[i][j];unsigned z=j;while(z&&m->e[i][z-1u].to>e.to){m->e[i][z]=m->e[i][z-1u];--z;}m->e[i][z]=e;}}m->rewires+=changed;return changed;}
static unsigned step_predicted(model*m,const uint8_t*x,const uint8_t*pred,mode which,unsigned edit_budget){unsigned i,j,hit=0;for(i=0;i<m->n;i++)if(x[i]<=1u)hit+=(unsigned)(pred[i]==x[i]);m->head=(m->head+1u)%HH;for(i=0;i<m->n;i++){m->x[i][m->head]=x[i];m->observed[i]=x[i];}if(m->count<HH)m->count++;for(i=0;i<m->n;i++)for(j=0;j<m->degree[i];j++){edge*e=&m->e[i][j];if(x[i]<=1u&&x[e->to]<=1u){if(x[i]==x[e->to])e->w=(uint8_t)(e->w>251u?255u:e->w+4u);else e->w=(uint8_t)(e->w<=4u?1u:e->w-3u);}}m->round++;if(m->round>SON_HISTORY&&m->round%16u==0u&&which!=FROZEN&&which!=PRODUCTION){if(which==STREAM_TOPD)streaming_topd(m);else choose_and_edit(m,which,edit_budget);}return hit;}
static unsigned step(model*m,const uint8_t*x,mode which,unsigned edit_budget){uint8_t pred[NN];predict(m,pred);return step_predicted(m,x,pred,which,edit_budget);}
static double purity(const model*m,unsigned phase){unsigned i,j,good=0,total=0;for(i=0;i<m->n;i++)for(j=0;j<m->degree[i];j++){unsigned a=group_of(i,m->n,phase&&m->round>700u),b=group_of(m->e[i][j].to,m->n,phase&&m->round>700u);good+=(a==b);total++;}return total?(double)good/total:0;}
static int same(const model*a,const model*b){unsigned i,j;if(a->n!=b->n||a->d!=b->d)return 0;for(i=0;i<a->n;i++){if(a->degree[i]!=b->degree[i])return 0;for(j=0;j<a->degree[i];j++)if(a->e[i][j].to!=b->e[i][j].to||a->e[i][j].w!=b->e[i][j].w)return 0;}return 1;}
/* Independent straightforward reference: exhaustive candidate scan, copied next topology. */
static void reference_step(model*m,const uint8_t*x){model q=*m;unsigned i,j;for(i=0;i<m->n;i++)for(j=0;j<m->degree[i];j++)q.e[i][j].w=m->e[i][j].w;q.head=(q.head+1u)%HH;for(i=0;i<m->n;i++)q.x[i][q.head]=x[i];if(q.count<HH)q.count++;for(i=0;i<q.n;i++)for(j=0;j<q.degree[i];j++){edge*e=&q.e[i][j];if(x[i]==x[e->to])e->w=(uint8_t)(e->w>251u?255u:e->w+4u);else e->w=(uint8_t)(e->w<=4u?1u:e->w-3u);}q.round++;
 if(q.round>SON_HISTORY&&q.round%16u==0u){for(i=0;i<q.n;i++){int best=-1,weak=-1;unsigned bs=0,ws=256;for(j=0;j<q.n;j++)if(i!=j&&!has(m,i,j)){unsigned z=0,k;for(k=0;k<q.count;k++)z+=(unsigned)(at(&q,i,k)==at(&q,j,k));if(z>bs||(z==bs&&(best<0||j<(unsigned)best))){bs=z;best=(int)j;}}for(j=0;j<q.degree[i];j++)if(q.e[i][j].w<ws||(q.e[i][j].w==ws&&(weak<0||q.e[i][j].to>q.e[i][weak].to))){ws=q.e[i][j].w;weak=(int)j;}if(best>=0&&bs>=5u){if(q.degree[i]<q.d)q.e[i][q.degree[i]++]=(edge){(uint16_t)best,96};else if(weak>=0&&bs>pair_score(&q,i,q.e[i][weak].to))q.e[i][weak]=(edge){(uint16_t)best,96};}for(j=1;j<q.degree[i];j++){edge z=q.e[i][j];unsigned k=j;while(k&&q.e[i][k-1].to>z.to){q.e[i][k]=q.e[i][k-1];k--;}q.e[i][k]=z;}}}
 *m=q;}
static int reference_test(void){model a,b;uint8_t x[NN];uint32_t r=99;unsigned t,i;init(&a,16,3,17,1);b=a;for(t=0;t<2000;t++){for(i=0;i<a.n;i++)x[i]=(uint8_t)(rnd(&r)>>31);step(&a,x,ADAPTIVE_A,NN);reference_step(&b,x);if(!same(&a,&b)){for(i=0;i<a.n;i++)if(a.degree[i]!=b.degree[i]||memcmp(a.e[i],b.e[i],a.degree[i]*sizeof(edge))){printf("ref_mismatch round=%u node=%u deg=%u/%u\n",t,i,a.degree[i],b.degree[i]);break;}return 0;}}return 1;}
static double avg(const double*x,unsigned n){double z=0;unsigned i;for(i=0;i<n;i++)z+=x[i];return z/n;}
static double ci(const double*x,unsigned n){double a=avg(x,n),v=0;unsigned i;for(i=0;i<n;i++){double d=x[i]-a;v+=d*d;}return 2.093*sqrt(v/(n-1u)/n);}
int main(int argc,char**argv){static const unsigned sizes[]={8,16,32,64,128,256};static const unsigned degrees[]={2,4,8,16};static const char*wn[] = {"correlated_markov","independent","periodic","switching","noisy"};unsigned si,di,seed,w;int focus=(argc==2&&strcmp(argv[1],"--canonical")==0);int good;if(argc>2||(argc==2&&!focus)){fprintf(stderr,"usage: mechanism_a_phase2 [--canonical]\n");return 64;}good=reference_test();printf("phase2 independent_reference=%s deterministic_tie=lowest_id bounded_arrays=yes\n",good?"PASS":"FAIL");if(!good)return 2;
 for(si=0;si<6;si++)for(di=0;di<4;di++){unsigned n=sizes[si],d=degrees[di];if(d>=n||(focus&&(n!=256u||(d!=8u&&d!=16u))))continue;for(w=0;w<5;w++){double purityv[5][SEEDS],pred[5][SEEDS],delta[SEEDS],delays[5][SEEDS];if(focus&&w==2u)continue;for(seed=0;seed<SEEDS;seed++){model m[5];uint32_t streams[NN];uint8_t x[NN],p[5][NN];unsigned t,k,hit[5]={0},prev_edits=0,delay[5]={501,501,501,501,501};for(k=0;k<n;k++)streams[k]=seeds[seed]^(0x9e3779b9u*(k+1u));for(k=0;k<5;k++)init(&m[k],n,d,seeds[seed],1u);for(k=1;k<5;k++)if(!same(&m[0],&m[k])||memcmp(m[0].initial_state,m[k].initial_state,n)!=0){printf("initialization_mismatch seed=%u arm=%u\n",seeds[seed],k);return 4;}for(t=0;t<STEPS;t++){unsigned budget=0;for(k=0;k<5;k++)predict(&m[k],p[k]);if(t==400u||t==700u)for(k=0;k<n;k++)streams[k]=seeds[seed]^(0x9e3779b9u*(k+1u))^(t==400u?0x243f6a88u:0xb7e15162u);observations(n,t,w,streams,x);{unsigned h[5];h[0]=step_predicted(&m[0],x,p[0],FROZEN,0);h[1]=step_predicted(&m[1],x,p[1],ADAPTIVE_A,NN);budget=m[1].rewires-prev_edits;prev_edits=m[1].rewires;h[2]=step_predicted(&m[2],x,p[2],RANDOM_EDIT,budget);h[3]=step_predicted(&m[3],x,p[3],ONLINE_CORR,NN);h[4]=step_predicted(&m[4],x,p[4],STREAM_TOPD,NN);if(t>=700u)for(k=0;k<5;k++){hit[k]+=h[k];if(w==3&&delay[k]==501u&&purity(&m[k],1)>=0.75)delay[k]=t-699u;}}}
 if(m[1].rewires!=m[2].rewires||m[1].candidate_checks!=m[2].candidate_checks||m[1].candidate_checks!=m[3].candidate_checks){printf("matched_budget_failure n=%u d=%u workload=%u seed=%u A_edits=%u random_edits=%u A_candidates=%llu random_candidates=%llu corr_candidates=%llu\n",n,d,w,seed,m[1].rewires,m[2].rewires,(unsigned long long)m[1].candidate_checks,(unsigned long long)m[2].candidate_checks,(unsigned long long)m[3].candidate_checks);return 3;}
 for(k=0;k<5;k++){purityv[k][seed]=purity(&m[k],w==3);pred[k][seed]=(double)hit[k]/(n*(STEPS-700u));delays[k][seed]=(double)delay[k];}delta[seed]=pred[1][seed]-pred[3][seed];if(focus)printf("phase2_seed n=%u d=%u workload=%s seed=%" PRIu32 " future_accuracy_frozen=%.6f A=%.6f random=%.6f online_corr=%.6f topD=%.6f paired_A_corr=%.6f purity_A=%.6f corr=%.6f edits_A=%u random=%u corr=%u topD=%u candidates_A=%llu corr=%llu topD=%llu\n",n,d,wn[w],seeds[seed],pred[0][seed],pred[1][seed],pred[2][seed],pred[3][seed],pred[4][seed],delta[seed],purityv[1][seed],purityv[3][seed],m[1].rewires,m[2].rewires,m[3].rewires,m[4].rewires,(unsigned long long)m[1].candidate_checks,(unsigned long long)m[3].candidate_checks,(unsigned long long)m[4].candidate_checks);}
 printf("phase2 n=%u d=%u workload=%s train=400 validation=300 heldout=500 seeds=%u heldout_future_prediction_pre_reveal freeze=%.4f A=%.4f matched_random=%.4f online_correlation=%.4f streaming_topD=%.4f paired_A_minus_corr=%.4f+-%0.4f purity freeze=%.4f A=%.4f random=%.4f corr=%.4f topD=%.4f candidate_eval_A_corr=%llu candidate_eval_topD=%llu model_bytes=%zu\n",n,d,wn[w],SEEDS,avg(pred[0],SEEDS),avg(pred[1],SEEDS),avg(pred[2],SEEDS),avg(pred[3],SEEDS),avg(pred[4],SEEDS),avg(delta,SEEDS),ci(delta,SEEDS),avg(purityv[0],SEEDS),avg(purityv[1],SEEDS),avg(purityv[2],SEEDS),avg(purityv[3],SEEDS),avg(purityv[4],SEEDS),(unsigned long long)n*(n-1u)*(STEPS/16u),(unsigned long long)n*(d*(n-1u)-d*(d-1u)/2u)*(STEPS/16u),sizeof(model));if(w==3)printf("switch_delay n=%u d=%u A=%.1f random=%.1f online_corr=%.1f streaming_topD=%.1f static=%.1f rounds_censored_at=500\n",n,d,avg(delays[1],SEEDS),avg(delays[2],SEEDS),avg(delays[3],SEEDS),avg(delays[4],SEEDS),avg(delays[0],SEEDS));}}
 return 0;}








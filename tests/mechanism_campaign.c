/* SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 */
#define main son_original_campaign_main
#include "scientific_campaign.c"
#undef main

enum { MECH_INPUT_PRESERVE, MECH_LOCAL_PREDICTION, MECH_BOUNDED_PLASTICITY, MECH_ONLINE_CORRELATION };

static unsigned lag_score(const model *m,unsigned i,unsigned j)
{
 unsigned k,good=0;
 for(k=1;k<m->hcount;k++){
  unsigned current=(m->hhead+8u-m->hcount+1u+k)%8u;
  unsigned previous=(current+7u)%8u;
  good+=(unsigned)(m->drivehist[i][current]==m->drivehist[j][previous]);
 }
 return good;
}

static unsigned state_score(const model *m,unsigned i,unsigned j){return score(m,i,j);}
static unsigned drive_score(const model *m,unsigned i,unsigned j){unsigned k,good=0;for(k=0;k<m->hcount;k++){unsigned x=(m->hhead+8u-m->hcount+1u+k)%8u;good+=(unsigned)(m->drivehist[i][x]==m->drivehist[j][x]);}return good;}

static unsigned select_rewire(model *m,unsigned tick,unsigned mode,unsigned edit_cap)
{
 unsigned i,j,changed=0;
 for(i=0;i<N;i++){
  int best=-1,weak=-1;unsigned bestscore=0,weakscore=0,weakweight=256;
  m->attempts++;
  for(j=0;j<N;j++)if((m->candidates[i]>>j)&1u){
   unsigned q;
   m->observations++;
   if(linked(m,i,j))continue;
   q=mode==MECH_LOCAL_PREDICTION?lag_score(m,i,j):(mode==MECH_ONLINE_CORRELATION?drive_score(m,i,j):state_score(m,i,j));
   if(q>bestscore||(q==bestscore&&(best<0||j<(unsigned)best))){bestscore=q;best=(int)j;}
  }
  if(changed>=edit_cap)continue;
  if(best<0||bestscore<(mode==MECH_LOCAL_PREDICTION?4u:4u))continue;
  if(m->degree[i]<D){
   m->edges[i][m->degree[i]++]=(link){(uint16_t)best,96};m->insertions++;changed++;
  }else{
   for(j=0;j<m->degree[i];j++){
    unsigned q=mode==MECH_LOCAL_PREDICTION?lag_score(m,i,m->edges[i][j].to):(mode==MECH_ONLINE_CORRELATION?drive_score(m,i,m->edges[i][j].to):state_score(m,i,m->edges[i][j].to));
    if(m->edges[i][j].w<weakweight||(m->edges[i][j].w==weakweight&&(weak<0||m->edges[i][j].to>m->edges[i][weak].to))){weakweight=m->edges[i][j].w;weak=(int)j;weakscore=q;}
   }
   if(weak>=0&&bestscore>weakscore){m->edges[i][weak]=(link){(uint16_t)best,96};m->replacements++;changed++;}
  }
  sort_edges(m,i);
 }
 m->changes[tick]=changed;
 return changed;
}

static void mechanism_step(model *m,const uint8_t *u,unsigned tick,unsigned mode)
{
 uint8_t next[N];unsigned i,j;
 for(i=0;i<N;i++){
  unsigned total=0,pos=0;m->state_ops++;
  if(mode==MECH_INPUT_PRESERVE){next[i]=u[i];continue;}
  for(j=0;j<m->degree[i];j++){link e=m->edges[i][j];total+=e.w;if(m->state[e.to])pos+=e.w;m->state_ops++;}
  next[i]=!total?u[i]:(2u*pos>total?1u:(2u*pos<total?0u:u[i]));
 }
 memcpy(m->state,next,N);append_history(m,u);mutate_weights(m,1);
 if((tick+1u)%INTERVAL==0&&m->hcount==8){
  unsigned slot=(tick+1u)/INTERVAL;
  if(mode==MECH_INPUT_PRESERVE)adaptive_rewire(m,slot);
  else if(mode==MECH_LOCAL_PREDICTION)select_rewire(m,slot,mode,N);
  else if(mode==MECH_ONLINE_CORRELATION)select_rewire(m,slot,mode,N);
  else select_rewire(m,slot,mode,N/4u);
 }
 if(tick>=TRAIN+VALIDATION)for(i=0;i<N;i++){unsigned k,idx=(m->state[i]<<1)|u[i],wp=0,wt=0;m->heldout_track+=(uint32_t)(m->state[i]==u[i]);m->heldout_samples++;m->info_joint[idx]++;for(k=0;k<m->degree[i];k++){link e=m->edges[i][k];wt+=e.w;if(u[e.to])wp+=e.w;}if(wt){unsigned prediction=2u*wp>wt?1u:0u;m->local_predictive_hits+=(uint64_t)(prediction==u[i]);m->local_predictive_total++;}}
}

static int run_mechanisms(void)
{
 unsigned wi,si,t;
 uint8_t drives[ROUNDS][N];
 printf("mechanisms: input_preserving=state[i]=u[i]; local_prediction=lagged_pair_match over up to 7 observations, threshold 4; bounded_plasticity=state_agreement threshold 4, max %u edits per %u-round epoch; train=%u validation=%u heldout=%u seeds=%u\n",N/4u,INTERVAL,TRAIN,VALIDATION,ROUNDS-TRAIN-VALIDATION,SEEDS);
 for(wi=0;wi<=W_DISCONNECTED;wi++){
  double prod_p[SEEDS],prod_t[SEEDS],prod_i[SEEDS],prod_lp[SEEDS],a_on_purity_delta[SEEDS],a_on_pred_delta[SEEDS],a_i[SEEDS],a_lp[SEEDS],b_i[SEEDS],b_lp[SEEDS],on_i[SEEDS],on_lp[SEEDS],c_i[SEEDS],c_lp[SEEDS],a_p[SEEDS],a_t[SEEDS],b_p[SEEDS],b_t[SEEDS],c_p[SEEDS],c_t[SEEDS],on_p[SEEDS],on_t[SEEDS],lagp[SEEDS],laga[SEEDS],lagb[SEEDS],lagc[SEEDS],lagon[SEEDS];
  double ra_p[SEEDS],rb_p[SEEDS],rc_p[SEEDS],ron_p[SEEDS],a_delta[SEEDS],b_delta[SEEDS],c_delta[SEEDS],on_delta[SEEDS],a_cost[SEEDS],b_cost[SEEDS],c_cost[SEEDS],on_cost[SEEDS];
  for(si=0;si<SEEDS;si++){
   model base,prod,a,b,c,on,ra,rb,rc,ron;unsigned lag_prod=ROUNDS-TRAIN-VALIDATION+1u,lag_a=ROUNDS-TRAIN-VALIDATION+1u,lag_b=ROUNDS-TRAIN-VALIDATION+1u,lag_c=ROUNDS-TRAIN-VALIDATION+1u,lag_on=ROUNDS-TRAIN-VALIDATION+1u;
   make_drives((workload)wi,seeds[si],drives);init_model(&base,seeds[si],(workload)wi,wi==W_RANDOM_GRAPH?3:2);
   prod=base;a=base;b=base;c=base;on=base;ra=base;rb=base;rc=base;ron=base;
   for(t=0;t<ROUNDS;t++){
    unsigned slot=(t+1u)/INTERVAL,buda=0,budb=0,budc=0;
    model_step(&prod,drives[t],M_ADAPTIVE,t,0,1);
    mechanism_step(&a,drives[t],t,MECH_INPUT_PRESERVE);
    mechanism_step(&b,drives[t],t,MECH_LOCAL_PREDICTION);
    mechanism_step(&c,drives[t],t,MECH_BOUNDED_PLASTICITY);
    mechanism_step(&on,drives[t],t,MECH_ONLINE_CORRELATION); if(wi==W_SWITCH&&t>=TRAIN+VALIDATION){unsigned d=t+1u-TRAIN-VALIDATION;if(lag_prod>ROUNDS-TRAIN-VALIDATION&&purity_at(&prod,W_SWITCH,t)>=0.75)lag_prod=d;if(lag_a>ROUNDS-TRAIN-VALIDATION&&purity_at(&a,W_SWITCH,t)>=0.75)lag_a=d;if(lag_b>ROUNDS-TRAIN-VALIDATION&&purity_at(&b,W_SWITCH,t)>=0.75)lag_b=d;if(lag_c>ROUNDS-TRAIN-VALIDATION&&purity_at(&c,W_SWITCH,t)>=0.75)lag_c=d;if(lag_on>ROUNDS-TRAIN-VALIDATION&&purity_at(&on,W_SWITCH,t)>=0.75)lag_on=d;}
    if((t+1u)%INTERVAL==0&&t+1u>=8u){buda=a.changes[slot];budb=b.changes[slot];budc=c.changes[slot];}
    model_step(&ra,drives[t],M_RANDOM,t,buda,1);
    model_step(&rb,drives[t],M_RANDOM,t,budb,1);
    model_step(&rc,drives[t],M_RANDOM,t,budc,1);
    model_step(&ron,drives[t],M_RANDOM,t,((t+1u)%INTERVAL==0&&t+1u>=8u)?on.changes[slot]:0u,1);
   }
   if(a.insertions+a.replacements!=ra.insertions+ra.replacements||b.insertions+b.replacements!=rb.insertions+rb.replacements||c.insertions+c.replacements!=rc.insertions+rc.replacements||on.insertions+on.replacements!=ron.insertions+ron.replacements||a.observations!=ra.observations||b.observations!=rb.observations||c.observations!=rc.observations||on.observations!=ron.observations){printf("mechanism_budget_mismatch workload=%s seed=%u\n",name((workload)wi),seeds[si]);return 3;}
   {metrics mp=measure(&prod,(workload)wi,0,0,drives),ma=measure(&a,(workload)wi,0,0,drives),mb=measure(&b,(workload)wi,0,0,drives),mc=measure(&c,(workload)wi,0,0,drives),mo=measure(&on,(workload)wi,0,0,drives),mra=measure(&ra,(workload)wi,0,0,drives),mrb=measure(&rb,(workload)wi,0,0,drives),mrc=measure(&rc,(workload)wi,0,0,drives),mro=measure(&ron,(workload)wi,0,0,drives);
    lagp[si]=(double)lag_prod;laga[si]=(double)lag_a;lagb[si]=(double)lag_b;lagc[si]=(double)lag_c;lagon[si]=(double)lag_on;a_on_purity_delta[si]=ma.purity-mo.purity;a_on_pred_delta[si]=ma.local_predictive-mo.local_predictive;prod_p[si]=mp.purity;prod_t[si]=mp.drive_tracking;prod_i[si]=mp.information;prod_lp[si]=mp.local_predictive;a_i[si]=ma.information;a_lp[si]=ma.local_predictive;b_i[si]=mb.information;b_lp[si]=mb.local_predictive;on_i[si]=mo.information;on_lp[si]=mo.local_predictive;c_i[si]=mc.information;c_lp[si]=mc.local_predictive;a_p[si]=ma.purity;a_t[si]=ma.drive_tracking;b_p[si]=mb.purity;b_t[si]=mb.drive_tracking;c_p[si]=mc.purity;c_t[si]=mc.drive_tracking;on_p[si]=mo.purity;on_t[si]=mo.drive_tracking;ra_p[si]=mra.purity;rb_p[si]=mrb.purity;rc_p[si]=mrc.purity;ron_p[si]=mro.purity;a_delta[si]=ma.drive_tracking-mp.drive_tracking;b_delta[si]=mb.drive_tracking-mp.drive_tracking;c_delta[si]=mc.drive_tracking-mp.drive_tracking;on_delta[si]=mo.drive_tracking-mp.drive_tracking;a_cost[si]=(double)a.observations;b_cost[si]=(double)b.observations;c_cost[si]=(double)c.observations;on_cost[si]=(double)on.observations;
   }
  }
  printf("mechanism_workload=%s production_purity=%.4f+-%0.4f tracking=%.4f+-%0.4f input_preserving_purity=%.4f+-%0.4f tracking=%.4f+-%0.4f paired_tracking_delta=%.4f+-%0.4f matched_random_purity=%.4f local_prediction_purity=%.4f+-%0.4f tracking=%.4f+-%0.4f paired_tracking_delta=%.4f+-%0.4f matched_random_purity=%.4f online_correlation_purity=%.4f+-%0.4f tracking=%.4f+-%0.4f paired_tracking_delta=%.4f+-%0.4f matched_random_purity=%.4f bounded_plasticity_purity=%.4f+-%0.4f tracking=%.4f+-%0.4f paired_tracking_delta=%.4f+-%0.4f matched_random_purity=%.4f candidate_evaluations_A=%.0f_B=%.0f_online_corr=%.0f_C=%.0f\n",name((workload)wi),mean(prod_p),ci95(prod_p),mean(prod_t),ci95(prod_t),mean(a_p),ci95(a_p),mean(a_t),ci95(a_t),mean(a_delta),ci95(a_delta),mean(ra_p),mean(b_p),ci95(b_p),mean(b_t),ci95(b_t),mean(b_delta),ci95(b_delta),mean(rb_p),mean(on_p),ci95(on_p),mean(on_t),ci95(on_t),mean(on_delta),ci95(on_delta),mean(ron_p),mean(c_p),ci95(c_p),mean(c_t),ci95(c_t),mean(c_delta),ci95(c_delta),mean(rc_p),mean(a_cost),mean(b_cost),mean(on_cost),mean(c_cost));printf("mechanism_information workload=%s production=%.4f input_preserving=%.4f local_prediction=%.4f online_correlation=%.4f bounded_plasticity=%.4f local_predictive_accuracy production=%.4f A=%.4f B=%.4f online_correlation=%.4f C=%.4f\n",name((workload)wi),mean(prod_i),mean(a_i),mean(b_i),mean(on_i),mean(c_i),mean(prod_lp),mean(a_lp),mean(b_lp),mean(on_lp),mean(c_lp));printf("mechanism_adaptation_delay workload=%s production=%.1f+-%0.1f input_preserving=%.1f+-%0.1f local_prediction=%.1f+-%0.1f online_correlation=%.1f+-%0.1f bounded_plasticity=%.1f+-%0.1f\n",name((workload)wi),mean(lagp),ci95(lagp),mean(laga),ci95(laga),mean(lagb),ci95(lagb),mean(lagon),ci95(lagon),mean(lagc),ci95(lagc));printf("mechanism_paired_A_vs_online_corr workload=%s link_purity_delta=%.4f+-%0.4f local_predictive_delta=%.4f+-%0.4f\n",name((workload)wi),mean(a_on_purity_delta),ci95(a_on_purity_delta),mean(a_on_pred_delta),ci95(a_on_pred_delta));
 }
 return 1;
}

int main(void){return run_mechanisms()?0:2;}

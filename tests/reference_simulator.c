/* SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 */
/* Deliberately simple array reference used by the test campaign. */
#include <stdint.h>
void son_reference_step(unsigned n,unsigned *state,const unsigned *drive,const unsigned *dst,const unsigned *weights,const unsigned *degree,unsigned dmax,unsigned *next){unsigned i,k;for(i=0;i<n;i++){unsigned total=0,pos=0;for(k=0;k<degree[i]&&k<dmax;k++){unsigned ix=i*dmax+k,w=weights[ix];total+=w;if(state[dst[ix]])pos+=w;}next[i]=!total?drive[i]:(2*pos>total?1:(2*pos<total?0:drive[i]));}for(i=0;i<n;i++)state[i]=next[i];}

"""Y1/Y2 tables. Every number is computed here from the CSVs written by semcm.c, sim.c and cmcodec.c."""
import pandas as pd,numpy as np,glob,sys
SC=["scene-"+s for s in "0061 0103 0553 0655 0757 0796 0916 1077 1094 1100".split()]
T9,T4=2.262157,2.776445; rng=np.random.default_rng(0); IDX=rng.integers(0,10,(10000,10))
def ratio_ci(num,den): num=num.loc[SC].values;den=den.loc[SC].values; r=num[IDX].sum(1)/den[IDX].sum(1); return num.sum()/den.sum(),*np.percentile(r,[2.5,97.5])
CN={4:["road","vehicle","vulnerable road user","other"],8:["road","sidewalk","static structure","vegetation","sky","vehicle","two-wheeler","pedestrian"]}
U='/home/claude/ext/user/results/phase1/'
import os
p1={}
for K in (4,8):
    f=[x for x in glob.glob(f'/tmp/claude-tool-results/*/project-files/*p1b_all_frames_raw_k{K}.csv')+[U+f'p1b_all_frames_raw_k{K}.csv'] if os.path.exists(x)][0]
    d=pd.read_csv(f);d=d[d.dataset=='nuScenes_Sweeps_12Hz'].copy();d['scene']=d.stream.str[:10];assert len(d)==6000 and sorted(d.scene.unique())==SC;p1[K]=d
out=[];rows=[];bitrows=[]
for K in (4,8):
    b=pd.read_csv(f'y1/bits_k{K}.csv');assert len(b)==6000 and sorted(b.scene.unique())==SC
    cols=['intra','chain_x2','chain10','chain30','star10','star30'];g=b.groupby('scene')[cols].sum()
    rate={c:(b[c].mean()+96)*12/1000 for c in cols}; rate['chaincoder']=(p1[K].yang_bits.mean()+96)*12/1000
    for c in cols:
        r,l,h=ratio_ci(g[c],g.intra);bitrows.append(dict(K=K,variant=c,kb_per_frame=b[c].mean()/1000,saving_pct=100*(1-r),ci_low=100*(1-h),ci_high=100*(1-l),sent_kbps_with_headers=rate[c]))
    s=pd.read_csv(f'y1/sim_k{K}.csv');h=pd.read_csv(f'y1/hist_k{K}.csv');assert sorted(s.scene.unique())==SC
    m={'independent':'chaincoder','chained_N10':'chain10','chained_N30':'chain30','star_N10':'star10','star_N30':'star30'}
    for (ch,de,dl),g in s.groupby(['channel','design','delay']):
        sc=g.groupby('scene')[['acc_sum','frames']].sum();a=100*sc.acc_sum/sc.frames
        sd=g[g.delay==dl].groupby('seed')[['lag_sum','frames','sync']].sum(); base=s[(s.channel==ch)&(s.design==de)&(s.delay==0)].groupby('seed')[['lag_sum','frames','sync']].sum()
        age=103.4+base.lag_sum/base.frames*1000/12
        hh=h[(h.channel==ch)&(h.design==de)].groupby('lag')['count'].sum().sort_index();cs=hh.cumsum()/hh.sum();q=lambda p:103.4+cs.index[np.searchsorted(cs.values,p)]*1000/12
        r=dict(K=K,channel=ch,design=de,delay_frames=dl,sent_kbps=rate[m[de]],accuracy=a.mean(),acc_hw=T9*a.std()/10**.5,mean_age_ms=age.mean(),age_hw=T4*age.std()/5**.5,p95_age=q(.95),p99_age=q(.99),in_sync=100*base['sync'].sum()/base.frames.sum())
        I=g.groupby('scene')[[f'I{i}' for i in range(1,K+1)]].sum();Un=g.groupby('scene')[[f'U{i}' for i in range(1,K+1)]].sum();v=[]
        for i in range(1,K+1): x,l,u=ratio_ci(I[f'I{i}'],Un[f'U{i}']);r['IoU_'+CN[K][i-1]]=x;r['lo_'+CN[K][i-1]]=l;r['hi_'+CN[K][i-1]]=u;v.append(x)
        r['mIoU']=np.mean(v);rows.append(r)
S=pd.DataFrame(rows);S.to_csv('y1/summary.csv',index=False);B=pd.DataFrame(bitrows);B.to_csv('y1/summary_bits.csv',index=False)
y=[]
for K in (4,8):
    fs=sorted(glob.glob(f'y2/out/{K}_*_*.csv')); 
    if len(fs)<30: print('Y2 K',K,'files',len(fs)); continue
    d=pd.concat(pd.read_csv(f,header=None,names='K mode scene cam frame bits motion ok enc_ms dec_ms'.split()) for f in fs);assert d.ok.all()
    d.to_csv(f'y2/per_frame_k{K}.csv',index=False);e=d[d.frame>0];assert (e.groupby('mode').size()==5940).all()
    g=e.pivot_table(index='scene',columns='mode',values='bits',aggfunc='sum'); c=p1[K][p1[K].frame_idx>0].groupby('scene').yang_bits.sum()
    for mo,n in enumerate(['spatial only','+ previous frame, co-located','+ previous frame, 32x32 block motion']):
        r,l,h=ratio_ci(g[mo],g[0]);r2,l2,h2=ratio_ci(g[mo],c);z=e[e['mode']==mo];ps=100*(1-g[mo]/g[0])
        y.append(dict(K=K,variant=n,kb=z.bits.mean()/1000,saving=100*(1-r),lo=100*(1-h),hi=100*(1-l),scene_min=ps.min(),scene_max=ps.max(),vs_chain=r2,vs_lo=l2,vs_hi=h2,motion_kb=z.motion.mean()/1000,enc_ms=z.enc_ms.median(),dec_ms=z.dec_ms.median(),frames=len(z),decoded=int(z.ok.sum())))
    y.append(dict(K=K,variant='chain coder, intra (existing P1b rows)',kb=p1[K][p1[K].frame_idx>0].yang_bits.mean()/1000,vs_chain=1.0,frames=5940))
Y=pd.DataFrame(y);Y.to_csv('y2/summary.csv',index=False)
pd.set_option('display.width',250,'display.max_columns',60)
if __name__=='__main__':
    print(B.round(3).to_string());print(S[S.channel=='random'].drop(columns=[c for c in S if c[:3] in('lo_','hi_')]).round(3).to_string());print(Y.round(3).to_string())

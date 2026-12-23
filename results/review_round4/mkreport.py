import pandas as pd,hashlib,os,shutil,json,subprocess,datetime
O='/mnt/user-data/outputs/review_round4';shutil.rmtree(O,ignore_errors=True);[os.makedirs(f'{O}/{d}') for d in('Y1','Y2')]
S=pd.read_csv('y1/summary.csv');B=pd.read_csv('y1/summary_bits.csv');Y=pd.read_csv('y2/summary.csv')
L=['# Review round 4: Y1 (packet loss) and Y2 (stronger temporal coder)','','Run on 23 December 2026 by Claude in its cloud workspace (2 CPU cores), on copies of the cached PIDNet-S maps from this repository (450x800, 6,000 nuScenes sweep frames per K, ten scenes). Tables are written by `mkreport.py` from the summary CSVs. Existing files in this repository were not changed.','','## Status','','| Experiment | Status |','|---|---|','| Y1, packet loss with a last-intra reference, class IoU, two-frame delay | Done, K = 4 and 8 |','| Y2, context-mixing temporal codec with real bitstream | Done, K = 4 and 8, leave-one-scene-out |','| Y3, FLIF and HEVC-SCC | NOT RUN. An automatic safety check blocked the build step in the cloud workspace. No substitute was used. |','','## Y1a. Real SemCM bits for each prediction structure','','`chain_x2` keeps adapted counts from frame 0, as in review_round2/X2. The other inter-frame rows restart from the trained table, so that they stay decodable after a loss: `chain10/30` at every refresh, `star10/30` at every frame. "Star" means that each inter frame refers only to the last intra frame. Saving is over frame-independent SemCM, with 95% scene-bootstrap intervals. All frames, refresh frames included.','','| K | Structure | kb/frame | Saving (%) | 95% interval | Sent kb/s with headers |','|---|---|---|---|---|---|']
for _,r in B.iterrows(): L.append(f'| {r.K} | {r.variant} | {r.kb_per_frame:.2f} | {r.saving_pct:.1f} | '+('-' if r.variant=='intra' else f'{r.ci_low:.1f} to {r.ci_high:.1f}')+f' | {r.sent_kbps_with_headers:.1f} |')
sm=pd.concat(pd.read_csv(f'y1/sim_k{K}.csv',usecols=['K','channel','design','delay','frames','sync']) for K in(4,8));z=sm[(sm.K==4)&(sm.channel=='random')&(sm.delay==0)].groupby('design')[['sync','frames']].sum()
L+=['','## Y1b. Map quality at 10% average loss','','Five seeds x 100 realisations x 60 streams (30,000 stream trials) per setting. "Independent" uses the chain coder; the inter-frame designs use SemCM bits from Y1a. With delay 2, the map displayed at frame t is compared with the sender\'s map at frame t+2 (167 ms). Age includes T_proc = 103.4 ms.']
for K in(4,8):
    rd='IoU_vulnerable road user' if K==4 else 'IoU_pedestrian'
    for ch in('random','burst50','burst100'):
        L+=['',f'### K = {K}, {ch}','',f'| Design | Sent kb/s | Accuracy (%) | Mean IoU | Vehicle IoU | {"Road-user" if K==4 else "Pedestrian"} IoU | Mean age (ms) | 99th pct. age | In sync (%) | Accuracy, delay 2 (%) | Mean IoU, delay 2 |','|---|---|---|---|---|---|---|---|---|---|---|']
        t=S[(S.K==K)&(S.channel==ch)]
        for d in('independent','star_N10','star_N30','chained_N10','chained_N30'):
            a=t[(t.design==d)&(t.delay_frames==0)].iloc[0];b=t[(t.design==d)&(t.delay_frames==2)].iloc[0]
            L.append(f'| {d} | {a.sent_kbps:.1f} | {a.accuracy:.2f} ± {a.acc_hw:.2f} | {a.mIoU:.3f} | {a.IoU_vehicle:.3f} | {a[rd]:.3f} | {a.mean_age_ms:.1f} ± {a.age_hw:.1f} | {a.p99_age:.0f} | {a.in_sync:.1f} | {b.accuracy:.2f} | {b.mIoU:.3f} |')
L+=['','### Check against the earlier simulator (K = 4, random loss)','','| Design | Accuracy here | Published | Age here | Published |','|---|---|---|---|---|']
for d,a,g in(('independent',99.41,112.6),('chained_N10',95.94,281.2),('chained_N30',91.32,917.4)):
    r=S[(S.K==4)&(S.channel=='random')&(S.design==d)&(S.delay_frames==0)].iloc[0];L.append(f'| {d} | {r.accuracy:.2f} | {a} | {r.mean_age_ms:.1f} | {g} |')
L+=['','The simulator is an independent C implementation with its own random numbers. Differences lie within the published intervals.','','## Y2. Context-mixing codec','','Up to 14 context predictions are mixed by logistic mixing. The model is trained on nine scenes (every third frame), then frozen; no state passes between frames. Real bitstreams; every frame was decoded and compared. Frames 1 to 99 of each stream (5,940 per row).','','| K | Variant | kb/frame | Saving over spatial only (%) | 95% interval | Range over scenes | Size relative to the chain coder | Motion bits (kb) | Decoded |','|---|---|---|---|---|---|---|---|---|']
for _,r in Y.iterrows():
    if pd.isna(r.saving): L.append(f'| {r.K} | {r.variant} | {r.kb:.2f} | - | - | - | 1.000 | - | not decoded here |')
    else: L.append(f'| {r.K} | {r.variant} | {r.kb:.2f} | {r.saving:.1f} | '+('-' if r.variant=='spatial only' else f'{r.lo:.1f} to {r.hi:.1f}')+' | '+('-' if r.variant=='spatial only' else f'{r.scene_min:.1f} to {r.scene_max:.1f}')+f' | {r.vs_chain:.3f} ({r.vs_lo:.3f} to {r.vs_hi:.3f}) | {r.motion_kb:.2f} | {int(r.decoded)}/{int(r.frames)} |')
L+=['','## Limits','','- In sim_k*.csv the column `sent_intra` is unused and always 0. Sent rates come from summary_bits.csv.','- The frozen Y2 model is a set of hash tables with millions of used entries (see `log.txt`). It is a test of redundancy, not a coder for a vehicle.','- Motion search is one 32x32 block size, +-20 px, integer accuracy. A better motion model could do better.','- Y2 times come from a shared cloud CPU under load and must not be compared with the paper\'s laptop timings.','- For K = 8 the released SemCM uses three neighbours (W, N, NW), not the four of Eq. (4). The port here follows the code.','- Loss is independent of packet size, as in the paper.','- Encoder and decoder of Y2 must be the same build, because the predictions use floating point.','']
open(f'{O}/REPORT.md','w').write('\n'.join(L))
for f in('semcm.c','sim.c','bits_k4.csv','bits_k8.csv','sim_k4.csv','sim_k8.csv','hist_k4.csv','hist_k8.csv','summary.csv','summary_bits.csv'): shutil.copy('y1/'+f,f'{O}/Y1/')
for f in('cmcodec.c','per_frame_k4.csv','per_frame_k8.csv','summary.csv','log.txt'): shutil.copy('y2/'+f,f'{O}/Y2/')
for f in('report.py','mkreport.py','runall.sh'): shutil.copy(f,O)
open(f'{O}/Y1/sanity.txt','w').write(open('y1/s4.txt').read()+open('y1/s8.txt').read()+'scenes: ten valid scenes asserted in report.py\nrows per K: 6000 (bits)\n')
json.dump(dict(date='2026-12-23',cpu=subprocess.run("grep -m1 'model name' /proc/cpuinfo",shell=True,capture_output=True,text=True).stdout.strip(),cores=os.cpu_count(),gcc=subprocess.run(['gcc','--version'],capture_output=True,text=True).stdout.split('\n')[0],flags='-O3 -march=native',repo_commit='2c9c2c6 (public clone)',note='input paths in the C files point to raw copies of the npz maps in the cloud workspace'),open(f'{O}/env.json','w'),indent=1)
with open(f'{O}/MANIFEST.csv','w') as m:
    m.write('file,bytes,sha256\n')
    for d,_,fs in os.walk(O):
        for f in sorted(fs):
            p=f'{d}/{f}'
            if f!='MANIFEST.csv': m.write(f'{os.path.relpath(p,O)},{os.path.getsize(p)},{hashlib.sha256(open(p,"rb").read()).hexdigest()}\n')

"""
exp_31: rebuild three packaged tables from raw per-frame / per-stream results (23 Dec 2026).

The tables below had been packaged from older runs and disagreed with the manuscript.
Every value is computed here from CSVs in this repository.

Outputs (results/corrected/):
  p3_packet_loss_summary.csv        from review_round2/X1 (per_stream.csv, aoi_hist.csv), phase2, review_round4
  temporal_ablation_summary.csv     from review_round2/X2/per_frame.csv
  pidnet_granularity_bits.csv       from phase1/pidnet_granularity_sweep_raw.csv
  e1_changed_pixel_mode.csv         from review_round/E1/e1_contour_raw.csv, frame 0 excluded
"""
from pathlib import Path
import numpy as np
import pandas as pd

R = Path("results"); OUT = R / "corrected"; OUT.mkdir(exist_ok=True)
SCENES = [f"scene-{s}" for s in "0061 0103 0553 0655 0757 0796 0916 1077 1094 1100".split()]
IDX = np.random.default_rng(0).integers(0, 10, (10000, 10))


def saving(var, base):
    v, b = var.loc[SCENES].values, base.loc[SCENES].values
    lo, hi = np.percentile(100 * (1 - v[IDX].sum(1) / b[IDX].sum(1)), [2.5, 97.5])
    per = 100 * (1 - v / b)
    return dict(saving_pct=100 * (1 - v.sum() / b.sum()), ci95_low=lo, ci95_high=hi, scene_min=per.min(), scene_max=per.max())


# 1. Packet loss
x1 = pd.read_csv(R / "review_round2/X1/per_stream.csv")
hist = pd.read_csv(R / "review_round2/X1/aoi_hist.csv")
p2 = pd.read_csv(R / "phase2/p2_slice_benchmark.csv").query("K == 4").set_index("Slices")["Mean_Frame_Bits"]
r4 = pd.read_csv(R / "review_round4/Y1/summary_bits.csv").query("K == 4").set_index("variant")["sent_kbps_with_headers"]
assert sorted(x1.scene.unique()) == SCENES
rows = []
for (ch, d), g in x1.groupby(["channel", "design"], sort=False):
    acc = 100 * g.groupby("scene").mean_pixel_acc.mean(); age = g.groupby("seed").mean_frame_aoi_ms.mean()
    h = hist[(hist.channel == ch) & (hist.design == d)].groupby("aoi_ms_rounded_0p1")["count"].sum().sort_index()
    c = h.cumsum() / h.sum(); q = lambda p: c.index[np.searchsorted(c.values, p)]
    if d.startswith("chain"):
        S = int(d.split("_S")[1]); sent, note = (p2[S] + 96 * S) * 12 / 1000, "chain coder, measured slices"
    elif d in ("semcm_N10", "semcm_N30"):
        sent, note = r4["chain" + d[-2:]], "counts reset at every refresh (review_round4/Y1)"
    else:
        sent, note = (g.sent_bits_per_frame.mean() + 96) * 12 / 1000, "lower bound: counts not reset after a repair"
    rows.append(dict(K=4, channel=ch, design=d, realised_packet_loss_pct=100 * g.realised_packet_loss.mean(), sent_kbps=sent, sent_note=note,
                     accuracy_pct=acc.mean(), accuracy_ci95_hw=2.262157 * acc.std() / 10 ** .5, mean_aoi_ms=age.mean(), mean_aoi_ci95_hw=2.776445 * age.std() / 5 ** .5,
                     p95_aoi_ms=q(.95), p99_aoi_ms=q(.99), max_stale_ms=g.max_stale_ms.max(), frames_in_sync_pct=100 * (1 - g.realised_frame_loss.mean())))
pd.DataFrame(rows).round(3).to_csv(OUT / "p3_packet_loss_summary.csv", index=False)

# 2. Temporal ablation (450x800, leave-one-scene-out)
x2 = pd.read_csv(R / "review_round2/X2/per_frame.csv"); assert sorted(x2.fold_test_scene.unique()) == SCENES
rows = []
for K in (4, 8):
    f = x2[x2.K == K]; g = f.groupby("fold_test_scene")[["intra_bits", "persistent_bits", "compact_temp_bits"]].sum()
    for v, n in (("persistent_bits", "Persistent counts"), ("compact_temp_bits", "Compact temporal")):
        rows.append(dict(K=K, dataset="nuScenes sweeps 12 Hz, 450x800", variant=n, frames=len(f), intra_bits_per_frame=f.intra_bits.mean(), variant_bits_per_frame=f[v].mean(), **saving(g[v], g.intra_bits)))
pd.DataFrame(rows).round(3).to_csv(OUT / "temporal_ablation_summary.csv", index=False)

# 3. Network sweep, bits only
s = pd.read_csv(R / "phase1/pidnet_granularity_sweep_raw.csv"); assert len(s) == 36000
s = s.groupby(["arch", "resolution"])[["k4_bits", "k8_bits", "k19_bits"]].agg("mean").reset_index(); s["frames"] = 6000
s.round(1).to_csv(OUT / "pidnet_granularity_bits.csv", index=False)

# 4. E1 changed-pixel mode without the frame-0 self-comparison
e = pd.read_csv(R / "review_round/E1/e1_contour_raw.csv"); e = e[e.frame_idx > 0]
rows = []
for K in (4, 8):
    f = e[e.K == K]; g = f.groupby("scene")[["intra_yang_bits", "inter_contour_bits"]].sum(); m = f["mode"].value_counts()
    rows.append(dict(K=K, frames=len(f), identical_frames=int(m.get("IDENTICAL", 0)), frames_where_changed_pixel_coding_won=int(m.get("INTER", 0)), intra_bits_per_frame=f.intra_yang_bits.mean(), with_mode_bits_per_frame=f.inter_contour_bits.mean(), **saving(g.inter_contour_bits, g.intra_yang_bits)))
pd.DataFrame(rows).round(3).to_csv(OUT / "e1_changed_pixel_mode.csv", index=False)
print("written:", *[p.name for p in sorted(OUT.glob("*.csv"))])

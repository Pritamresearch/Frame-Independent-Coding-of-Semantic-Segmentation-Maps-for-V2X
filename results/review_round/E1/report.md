# E1: changed-pixel mode and extra SemCM contexts

Rewritten on 23 December 2026 (release v1.1-paper). The first version called the changed-pixel mode a "faithful inter-frame contour coder" and reported savings of 0.67% and 0.87%. Both statements were wrong.

## What was run

**Changed-pixel mode** (`inter_frame_benchmark.py`). The positions and labels of the pixels that differ from the previous frame are compressed with DEFLATE. The mode is used when it is smaller than the chain-coded frame. An 8-bit flag signals the mode, and an identical map costs the flag alone. This is not a contour coder and does not reproduce Yang et al. (arXiv:2610.40887).

**Error in the first version.** Frame 0 of each stream was compared with itself, so 60 frames per K were counted as "identical" at a cost of 8 bits. The per-frame file `e1_contour_raw.csv` still holds these rows. The table below excludes frame 0.

| K | Frames | Identical to the previous map | Changed-pixel coding smaller | Chain coding (bits) | With the mode (bits) | Saving |
|---|---|---|---|---|---|---|
| 4 | 5940 | 72 | 0 | 2650.0 | 2657.5 | -0.28% [-0.32, -0.25] |
| 8 | 5940 | 20 | 0 | 5440.1 | 5447.9 | -0.14% [-0.17, -0.12] |

The mode never wins when at least one pixel has changed. The table is written by `experiments/exp_31_correct_final_tables.py`.

**Extra SemCM contexts, K = 4.** Adding the label two frames back, or a change flag, raised the cost by 14.5% and 11.7% over the coder's own spatial baseline of 6,161.8 bits (`results.csv`). That coder adapts online without trained tables and is weaker than the released SemCM (4,554 bits), so these figures hold only within this test. The main temporal results are in `results/review_round2/X2` and `results/review_round4/Y2`.

## Public code

The repository named in arXiv:2610.40887 (InterDigitalInc/LosslessSegmentationMapCompression) contained only the intra coder when checked on 23 December 2026 (commit fe3f2f1). No public code for CC-SMC was found.

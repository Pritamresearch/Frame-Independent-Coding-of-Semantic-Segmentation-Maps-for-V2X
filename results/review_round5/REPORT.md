# Review round 5: loss-rate sweep and delay compensation

Run on 23 December 2026 by Claude (Anthropic) in its cloud workspace, on copies of the cached PIDNet-S maps of this repository (450x800, 6,000 nuScenes sweep frames per K). The authors must review these results. The C programs read raw maps from `/home/claude/w/`; change that path to run them elsewhere. One byte per pixel holds the label, starting at 1, in the order camera, frame, row, column.

## Loss rate (Supplementary Table S18)

`loss_sweep/sim_loss.c` is the simulator of `review_round4/Y1` with independent losses of 1, 5, 10, 20, 30 and 50%. Five seeds, 100 channel realisations and 60 streams per setting; frame 0 always arrives. In the design names, `chained` refers to the previous frame and `star` to the last intra frame. `delay` is in frames. Column `channel` holds the loss rate.

## Delay compensation (Supplementary Table S19)

`delay_comp/delaycomp.c` shifts the newest received map two frames (167 ms) ahead, with motion estimated from the last two received maps. No packet loss, 97 frames per stream. Files `out_K_scene.csv` hold sums over frames per camera; divide `accuracy_sum_over_frames` by `frames`. The three penalties are 0.0003 (`u_l1`), 0.001 (`u_l2`) and 0.003 (`u_l3`); the last was chosen in every leave-one-scene-out fold. Small class: vulnerable road user at K = 4, person and rider at K = 8. Intervals are 95% scene-cluster bootstrap intervals of the gain.

| K | Receiver | Accuracy (%) | Mean IoU | Small-class IoU | Interval of the gain |
|---|---|---|---|---|---|
| 4 | Show the last map | 92.49 | 0.637 | 0.223 | - |
| 4 | One vector per map | 92.79 | 0.658 | 0.276 | 0.009 to 0.081 |
| 4 | Local field, lambda = 0.003 | 92.64 | 0.652 | 0.269 | 0.022 to 0.059 |
| 4 | Field fitted to the later map (reference, not a method) | 96.68 | 0.790 | 0.490 | 0.173 to 0.325 |
| 8 | Show the last map | 84.24 | 0.581 | 0.221 | - |
| 8 | One vector per map | 84.73 | 0.600 | 0.277 | 0.007 to 0.090 |
| 8 | Local field, lambda = 0.003 | 84.76 | 0.599 | 0.273 | 0.024 to 0.065 |
| 8 | Field fitted to the later map (reference, not a method) | 92.70 | 0.740 | 0.474 | 0.151 to 0.315 |

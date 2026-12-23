# Review round 4: Y1 (packet loss) and Y2 (stronger temporal coder)

Run on 23 December 2026 by Claude in its cloud workspace (2 CPU cores), on copies of the cached PIDNet-S maps from this repository (450x800, 6,000 nuScenes sweep frames per K, ten scenes). Tables are written by `mkreport.py` from the summary CSVs. Existing files in this repository were not changed.

## Status

| Experiment | Status |
|---|---|
| Y1, packet loss with a last-intra reference, class IoU, two-frame delay | Done, K = 4 and 8 |
| Y2, context-mixing temporal codec with real bitstream | Done, K = 4 and 8, leave-one-scene-out |
| Y3, FLIF and HEVC-SCC | NOT RUN. An automatic safety check blocked the build step in the cloud workspace. No substitute was used. |

## Y1a. Real SemCM bits for each prediction structure

`chain_x2` keeps adapted counts from frame 0, as in review_round2/X2. The other inter-frame rows restart from the trained table, so that they stay decodable after a loss: `chain10/30` at every refresh, `star10/30` at every frame. "Star" means that each inter frame refers only to the last intra frame. Saving is over frame-independent SemCM, with 95% scene-bootstrap intervals. All frames, refresh frames included.

| K | Structure | kb/frame | Saving (%) | 95% interval | Sent kb/s with headers |
|---|---|---|---|---|---|
| 4 | intra | 4.54 | 0.0 | - | 55.7 |
| 4 | chain_x2 | 4.17 | 8.3 | 7.3 to 9.5 | 51.1 |
| 4 | chain10 | 4.30 | 5.3 | 4.7 to 6.0 | 52.8 |
| 4 | chain30 | 4.24 | 6.7 | 5.9 to 7.6 | 52.0 |
| 4 | star10 | 4.42 | 2.7 | 2.2 to 3.2 | 54.2 |
| 4 | star30 | 4.43 | 2.6 | 2.0 to 3.1 | 54.3 |
| 8 | intra | 10.52 | 0.0 | - | 127.4 |
| 8 | chain_x2 | 9.97 | 5.2 | 3.4 to 8.1 | 120.8 |
| 8 | chain10 | 10.16 | 3.4 | 2.1 to 5.4 | 123.1 |
| 8 | chain30 | 10.06 | 4.3 | 2.8 to 6.8 | 121.9 |
| 8 | star10 | 10.43 | 0.9 | 0.3 to 1.8 | 126.3 |
| 8 | star30 | 10.47 | 0.5 | 0.0 to 1.2 | 126.8 |

## Y1b. Map quality at 10% average loss

Five seeds x 100 realisations x 60 streams (30,000 stream trials) per setting. "Independent" uses the chain coder; the inter-frame designs use SemCM bits from Y1a. With delay 2, the map displayed at frame t is compared with the sender's map at frame t+2 (167 ms). Age includes T_proc = 103.4 ms.

### K = 4, random

| Design | Sent kb/s | Accuracy (%) | Mean IoU | Vehicle IoU | Road-user IoU | Mean age (ms) | 99th pct. age | In sync (%) | Accuracy, delay 2 (%) | Mean IoU, delay 2 |
|---|---|---|---|---|---|---|---|---|---|---|
| independent | 32.9 | 99.42 ± 0.14 | 0.960 | 0.963 | 0.898 | 112.4 ± 0.2 | 187 | 90.2 | 92.36 | 0.633 |
| star_N10 | 54.2 | 98.56 ± 0.35 | 0.913 | 0.907 | 0.803 | 158.9 ± 0.9 | 937 | 83.0 | 91.98 | 0.624 |
| star_N30 | 54.3 | 98.53 ± 0.35 | 0.914 | 0.906 | 0.809 | 203.2 ± 4.4 | 2353 | 84.1 | 91.92 | 0.622 |
| chained_N10 | 52.8 | 95.99 ± 1.01 | 0.791 | 0.757 | 0.561 | 279.5 ± 5.1 | 1437 | 59.4 | 90.93 | 0.597 |
| chained_N30 | 52.0 | 91.42 ± 2.29 | 0.634 | 0.539 | 0.313 | 909.4 ± 24.5 | 4270 | 32.8 | 88.49 | 0.541 |

### K = 4, burst50

| Design | Sent kb/s | Accuracy (%) | Mean IoU | Vehicle IoU | Road-user IoU | Mean age (ms) | 99th pct. age | In sync (%) | Accuracy, delay 2 (%) | Mean IoU, delay 2 |
|---|---|---|---|---|---|---|---|---|---|---|
| independent | 32.9 | 99.38 ± 0.15 | 0.958 | 0.961 | 0.895 | 114.1 ± 0.1 | 270 | 90.2 | 92.34 | 0.633 |
| star_N10 | 54.2 | 98.52 ± 0.36 | 0.912 | 0.904 | 0.803 | 161.7 ± 4.1 | 1020 | 83.1 | 91.95 | 0.623 |
| star_N30 | 54.3 | 98.57 ± 0.36 | 0.917 | 0.907 | 0.817 | 199.6 ± 6.2 | 2353 | 84.6 | 91.93 | 0.623 |
| chained_N10 | 52.8 | 96.35 ± 0.91 | 0.808 | 0.777 | 0.595 | 264.3 ± 3.8 | 1437 | 63.2 | 91.07 | 0.601 |
| chained_N30 | 52.0 | 92.00 ± 2.13 | 0.653 | 0.563 | 0.344 | 843.2 ± 18.5 | 4187 | 37.1 | 88.77 | 0.547 |

### K = 4, burst100

| Design | Sent kb/s | Accuracy (%) | Mean IoU | Vehicle IoU | Road-user IoU | Mean age (ms) | 99th pct. age | In sync (%) | Accuracy, delay 2 (%) | Mean IoU, delay 2 |
|---|---|---|---|---|---|---|---|---|---|---|
| independent | 32.9 | 99.31 ± 0.17 | 0.954 | 0.955 | 0.889 | 118.4 ± 0.3 | 353 | 90.1 | 92.30 | 0.632 |
| star_N10 | 54.2 | 98.44 ± 0.39 | 0.909 | 0.899 | 0.798 | 169.8 ± 2.6 | 1103 | 83.3 | 91.90 | 0.622 |
| star_N30 | 54.3 | 98.47 ± 0.39 | 0.912 | 0.900 | 0.808 | 209.6 ± 11.1 | 2437 | 84.5 | 91.87 | 0.621 |
| chained_N10 | 52.8 | 96.93 ± 0.78 | 0.834 | 0.809 | 0.648 | 242.5 ± 4.8 | 1437 | 69.5 | 91.28 | 0.606 |
| chained_N30 | 52.0 | 93.11 ± 1.82 | 0.690 | 0.612 | 0.409 | 735.2 ± 18.8 | 4103 | 45.7 | 89.29 | 0.559 |

### K = 8, random

| Design | Sent kb/s | Accuracy (%) | Mean IoU | Vehicle IoU | Pedestrian IoU | Mean age (ms) | 99th pct. age | In sync (%) | Accuracy, delay 2 (%) | Mean IoU, delay 2 |
|---|---|---|---|---|---|---|---|---|---|---|
| independent | 66.4 | 98.75 ± 0.42 | 0.953 | 0.963 | 0.897 | 112.4 ± 0.2 | 187 | 90.2 | 84.00 | 0.577 |
| star_N10 | 126.3 | 97.05 ± 0.92 | 0.900 | 0.907 | 0.802 | 158.9 ± 0.9 | 937 | 83.0 | 83.31 | 0.566 |
| star_N30 | 126.8 | 97.01 ± 0.91 | 0.902 | 0.906 | 0.806 | 203.2 ± 4.4 | 2353 | 84.1 | 83.17 | 0.564 |
| chained_N10 | 123.1 | 91.87 ± 2.52 | 0.759 | 0.757 | 0.560 | 279.5 ± 5.1 | 1437 | 59.4 | 81.40 | 0.536 |
| chained_N30 | 121.9 | 82.58 ± 5.32 | 0.574 | 0.539 | 0.312 | 909.4 ± 24.5 | 4270 | 32.8 | 76.40 | 0.466 |

### K = 8, burst50

| Design | Sent kb/s | Accuracy (%) | Mean IoU | Vehicle IoU | Pedestrian IoU | Mean age (ms) | 99th pct. age | In sync (%) | Accuracy, delay 2 (%) | Mean IoU, delay 2 |
|---|---|---|---|---|---|---|---|---|---|---|
| independent | 66.4 | 98.69 ± 0.44 | 0.951 | 0.961 | 0.894 | 114.1 ± 0.1 | 270 | 90.2 | 83.96 | 0.576 |
| star_N10 | 126.3 | 96.98 ± 0.94 | 0.899 | 0.904 | 0.802 | 161.7 ± 4.1 | 1020 | 83.1 | 83.26 | 0.565 |
| star_N30 | 126.8 | 97.09 ± 0.89 | 0.904 | 0.907 | 0.815 | 199.6 ± 6.2 | 2353 | 84.6 | 83.20 | 0.565 |
| chained_N10 | 123.1 | 92.60 ± 2.29 | 0.778 | 0.777 | 0.594 | 264.3 ± 3.8 | 1437 | 63.2 | 81.65 | 0.540 |
| chained_N30 | 121.9 | 83.76 ± 4.95 | 0.596 | 0.563 | 0.343 | 843.2 ± 18.5 | 4187 | 37.1 | 76.96 | 0.473 |

### K = 8, burst100

| Design | Sent kb/s | Accuracy (%) | Mean IoU | Vehicle IoU | Pedestrian IoU | Mean age (ms) | 99th pct. age | In sync (%) | Accuracy, delay 2 (%) | Mean IoU, delay 2 |
|---|---|---|---|---|---|---|---|---|---|---|
| independent | 66.4 | 98.56 ± 0.47 | 0.947 | 0.955 | 0.889 | 118.4 ± 0.3 | 353 | 90.1 | 83.89 | 0.575 |
| star_N10 | 126.3 | 96.85 ± 0.98 | 0.895 | 0.899 | 0.798 | 169.8 ± 2.6 | 1103 | 83.3 | 83.17 | 0.564 |
| star_N30 | 126.8 | 96.91 ± 0.94 | 0.899 | 0.900 | 0.807 | 209.6 ± 11.1 | 2437 | 84.5 | 83.10 | 0.563 |
| chained_N10 | 123.1 | 93.79 ± 1.93 | 0.809 | 0.809 | 0.648 | 242.5 ± 4.8 | 1437 | 69.5 | 82.04 | 0.546 |
| chained_N30 | 121.9 | 86.01 ± 4.27 | 0.640 | 0.612 | 0.408 | 735.2 ± 18.8 | 4103 | 45.7 | 77.98 | 0.487 |

### Check against the earlier simulator (K = 4, random loss)

| Design | Accuracy here | Published | Age here | Published |
|---|---|---|---|---|
| independent | 99.42 | 99.41 | 112.4 | 112.6 |
| chained_N10 | 95.99 | 95.94 | 279.5 | 281.2 |
| chained_N30 | 91.42 | 91.32 | 909.4 | 917.4 |

The simulator is an independent C implementation with its own random numbers. Differences lie within the published intervals.

## Y2. Context-mixing codec

Up to 14 context predictions are mixed by logistic mixing. The model is trained on nine scenes (every third frame), then frozen; no state passes between frames. Real bitstreams; every frame was decoded and compared. Frames 1 to 99 of each stream (5,940 per row).

| K | Variant | kb/frame | Saving over spatial only (%) | 95% interval | Range over scenes | Size relative to the chain coder | Motion bits (kb) | Decoded |
|---|---|---|---|---|---|---|---|---|
| 4 | spatial only | 3.05 | 0.0 | - | - | 1.152 (1.129 to 1.180) | 0.00 | 5940/5940 |
| 4 | + previous frame, co-located | 2.80 | 8.1 | 5.8 to 10.6 | 1.1 to 15.5 | 1.058 (1.022 to 1.098) | 0.00 | 5940/5940 |
| 4 | + previous frame, 32x32 block motion | 2.99 | 2.2 | -0.2 to 5.0 | -3.2 to 11.0 | 1.127 (1.086 to 1.170) | 0.31 | 5940/5940 |
| 4 | chain coder, intra (existing P1b rows) | 2.65 | - | - | - | 1.000 | - | not decoded here |
| 8 | spatial only | 6.05 | 0.0 | - | - | 1.112 (1.092 to 1.136) | 0.00 | 5940/5940 |
| 8 | + previous frame, co-located | 5.77 | 4.7 | 2.3 to 8.2 | 0.4 to 17.3 | 1.060 (1.022 to 1.093) | 0.00 | 5940/5940 |
| 8 | + previous frame, 32x32 block motion | 6.11 | -1.0 | -4.7 to 3.7 | -8.5 to 14.4 | 1.123 (1.073 to 1.171) | 0.63 | 5940/5940 |
| 8 | chain coder, intra (existing P1b rows) | 5.44 | - | - | - | 1.000 | - | not decoded here |

## Limits

- In sim_k*.csv the column `sent_intra` is unused and always 0. Sent rates come from summary_bits.csv.
- The frozen Y2 model is a set of hash tables with millions of used entries (see `log.txt`). It is a test of redundancy, not a coder for a vehicle.
- Motion search is one 32x32 block size, +-20 px, integer accuracy. A better motion model could do better.
- Y2 times come from a shared cloud CPU under load and must not be compared with the paper's laptop timings.
- For K = 8 the released SemCM uses three neighbours (W, N, NW), not the four of Eq. (4). The port here follows the code.
- Loss is independent of packet size, as in the paper.
- Encoder and decoder of Y2 must be the same build, because the predictions use floating point.

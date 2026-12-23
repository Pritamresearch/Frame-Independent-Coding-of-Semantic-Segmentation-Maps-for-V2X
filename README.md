# Frame-Independent Coding of Semantic Segmentation Maps for V2X

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
![Python 3.12](https://img.shields.io/badge/Python-3.12-brightgreen.svg)
![C++17](https://img.shields.io/badge/C%2B%2B-17-orange.svg)
![PyTorch 2.6](https://img.shields.io/badge/PyTorch-2.6-red.svg)
![CUDA 12.4](https://img.shields.io/badge/CUDA-12.4-green.svg)

Code, benchmark scripts and per-frame results for the manuscript

> **Sharing Compressed Camera Segmentation Maps Between Connected Vehicles Frame by Frame**
> Pritam Chakraborty and Anjan Bandyopadhyay
> School of Computer Engineering, Kalinga Institute of Industrial Technology, Bhubaneswar, India
> Contact: `pritam23@ieee.org`

The code version cited in the manuscript is the tag **`v1.2-paper`**. It adds review round 5 and corrects earlier releases; see [ERRATA.md](ERRATA.md).

---

## 1. Overview

Connected vehicles can share camera views as semantic segmentation maps, which any receiver decodes without a learned model. This repository measures how many bits such maps need, whether consecutive frames should be coded jointly, how they behave under packet loss, and whether the chain fits an NR-V2X sidelink.

**Data.** nuScenes v1.0-mini (10 scenes; 2,424 keyframes at 2 Hz and 6,000 sweep frames at about 12 Hz from 60 camera streams) and five South and Southeast Asian dashcam clips (3,673 frames at native rate, 1,399 after subsampling). A sixth, night-time clip (Bhubaneswar, 1,811 frames) is reported separately. Every chain-coded frame at full resolution (31,822 frames for K = 4 and K = 8) was decoded and compared bit-exactly with the original.

### Main findings (PIDNet-S, 450×800)

1. **Bit cost.** Context-adaptive chain coding (Yang et al., 2026) needs **2.65 kb** per frame at K = 4 and 5.44 kb at K = 8, 2.7 and 2.3 times less than JPEG-XL lossless and 4.6 times less than JPEG-LS.
2. **Temporal redundancy is modest.** The previous frame saves a pixel-context coder (SemCM) **8.2%** at K = 4 and 5.2% at K = 8 on held-out scenes, and a stronger context-mixing coder 8.1% and 4.7%. Chain coding without any temporal context is still smaller than both.
3. **Packet loss.** At 10% random loss, frame-independent coding keeps **99.4%** pixel accuracy and adds 9.2 ms of mean age of information (AoI). Prediction from the previous frame with intra refresh every 10 frames falls to **95.9%** and adds 177.8 ms, for a saving of 5.3% of the bits. Prediction from the last intra frame keeps 98.6% but saves only 2.7%. Independent frames stay the most accurate at every loss rate from 1 to 50%. These figures exclude processing delay: 167 ms later, the IoU of vulnerable road users is 0.22, and motion extrapolation at the receiver raises it only to 0.27.
4. **Slicing.** Four slices per frame lower the 95th-percentile frame-average AoI under random loss (186.7 → 145.1 ms), but not the AoI of any pixel, and give no gain under 50–100 ms fading bursts. With one slice per transport block they cost 62% of sidelink capacity.
5. **Failure modes.** At night the networks can collapse to single-class maps (48 bits with chain coding), so a cheap map can be a wrong map.
6. **Sidelink capacity (analytic).** With 3GPP Release 16 assumptions (20 MHz, 30 kHz SCS, MCS 16, assumed usable share ρ = 0.6), one channel carries an estimated **367** four-class camera streams at 10 Hz with one frame per transport block, about **500** when each vehicle aggregates its six cameras, and 139 to 514 across the assumptions tested.

---

## 2. Processing chain

```text
[6 cameras] → preprocess (41.9 ms) → PIDNet-S, batch of 6, FP16 (97.1 ms)
            → class projection (K = 4, 8, 19) → chain coder (3.0 ms/frame)
            → NR-V2X sidelink (2.1 ms at 10 Mb/s, 12-byte header) → decoder (1.1 ms/frame)
```

---

## 3. Class projections

Defined in [`carle/classes.py`](carle/classes.py) (Cityscapes train IDs → K classes):

| K | Class | Cityscapes IDs |
|---|---|---|
| 4 | Road | 0 |
| 4 | Vehicle | 13–16 (car, truck, bus, train) |
| 4 | Vulnerable road user | 11, 12, 17, 18 (person, rider, motorcycle, bicycle) |
| 4 | Other | 1–10 |
| 8 | Road | 0 |
| 8 | Sidewalk | 1 |
| 8 | Static structure | 2–7 |
| 8 | Vegetation and terrain | 8, 9 |
| 8 | Sky | 10 |
| 8 | Vehicle | 13–16 |
| 8 | Two-wheeler | 17, 18 |
| 8 | Person and rider | 11, 12 |
| 19 | All Cityscapes classes | 0–18 |

---

## 4. Coders evaluated

| Coder | Implementation | Notes |
|---|---|---|
| Chain coding | Yang et al. (2026), `baselines/yang2026/` | Frame-independent, context-adaptive extended chain coding |
| SemCM | `carle/rigorous_codecs.py` (Numba) | Pixel-context arithmetic coder; intra and inter-frame variants |
| JPEG-XL | libjxl, effort 9 | Lossless |
| WebP | libwebp | Lossless |
| JPEG-LS | CharLS 2.4.5 | Lossless; 12 Hz sweeps only |
| PNG | level 9 | Full resolution only |

JBIG1 and JBIG2 could not be run in this environment (see `results/review_round*/BLOCKED.csv`).

---

## 5. Coded size at 450×800 (kb per frame, all frames)

| K | Coder | nuScenes 2 Hz | nuScenes 12 Hz | Field | Field, subsampled |
|:---:|---|:---:|:---:|:---:|:---:|
| 4 | **Chain coding** | **2.61** | **2.65** | **2.91** | **3.28** |
| 4 | SemCM | 4.52 | 4.55 | 5.35 | 5.95 |
| 4 | JPEG-XL e9 | 6.94 | 7.03 | 7.65 | 8.40 |
| 4 | WebP lossless | 9.13 | 9.22 | 10.93 | 12.15 |
| 4 | JPEG-LS | — | 12.07 | — | — |
| 8 | **Chain coding** | **5.49** | **5.44** | **4.92** | **5.25** |
| 8 | SemCM | 10.81 | 10.64 | 10.38 | 11.00 |
| 8 | JPEG-XL e9 | 12.80 | 12.74 | 12.25 | 12.95 |
| 8 | WebP lossless | 18.98 | 18.76 | 18.25 | 19.25 |
| 8 | JPEG-LS | — | 24.34 | — | — |

---

## 6. Repository layout

```text
baselines/yang2026/      Chain coder of Yang et al. (2026), BSD 3-Clause (see its LICENSE)
carle/                   Class mappings, PIDNet inference, SemCM and helper codecs
configs/                 Field-clip metadata
experiments/             Numbered pipeline scripts (exp_01 … exp_31)
results/phase0 … phase5/ Benchmark outputs of the main pipeline
results/review_round/    Review experiments E1–E9 (script, raw CSV and report in each folder)
results/review_round2/   Review experiments X1–X5 (script, raw CSV and sanity check in each folder)
results/review_round4/   Experiments Y1 (prediction structures, class IoU, delay) and Y2 (context-mixing coder)
results/review_round5/   Loss rates from 1 to 50% and delay compensation at the receiver
results/corrected/       Tables rebuilt from raw data by exp_31
results/superseded/      Replaced files, kept for the record
results/final/           Packaged tables and SHA-256 manifest written by reproduce_all.py
tests/                   Unit tests (class mappings, codec round trips)
legacy/                  Submodule: earlier conference code (Pritamresearch/carle-v2x)
reproduce_all.py         Recomputation audit and table packaging
```

Several experiments exist in more than one version. The scripts that produced the packaged tables are listed, table by table, in `reproduce_all.py` (`tables_to_copy`) and recorded in `results/final/manifest.json`.

---

## 7. Setup and reproduction

### What is not in this repository

* **Datasets** (nuScenes, Cityscapes, IDD) and the **dashcam clips**: obtain nuScenes v1.0-mini from its maintainers and place it under `data/`.
* **PIDNet weights**: download the Cityscapes-trained PIDNet-S/M/L checkpoints from the official PIDNet repository (https://github.com/XuJiacong/PIDNet).
* **Cached label maps** (`results/**/cache_pidnet*/`): large derived files, regenerated by the caching scripts below.

### Environment

```bash
python -m venv .venv
# Windows
.\.venv\Scripts\activate
# Linux / macOS
source .venv/bin/activate
pip install -r requirements.txt
```

Install the PyTorch build that matches your CUDA version from https://pytorch.org if the pinned wheel does not fit your system.

### Build the chain coder

```bash
cd baselines/yang2026
make            # Linux / macOS, produces ./encoder and ./decoder
# Windows (MinGW-w64):
g++ -std=c++17 -O3 -static source/commonlib/*.cpp source/arithmetic_coder/*.cpp source/arithmetic_coder/third_party/*.cpp source/encoder/*.cpp -I source/commonlib -I source/arithmetic_coder -I source/arithmetic_coder/third_party -I source/encoder -o encoder.exe
g++ -std=c++17 -O3 -static source/commonlib/*.cpp source/arithmetic_coder/*.cpp source/arithmetic_coder/third_party/*.cpp source/decoder/*.cpp -I source/commonlib -I source/arithmetic_coder -I source/arithmetic_coder/third_party -I source/decoder -o decoder.exe
cd ../..
```

### Run

```bash
pytest -q tests                                   # unit tests
python experiments/exp_17_cache_pidnet_half.py    # build the 450x800 label-map caches
python experiments/exp_19_p1b_all_frames.py       # all-frame codec benchmark at 450x800
python reproduce_all.py                           # recompute 200-frame subsets, package tables
```

`reproduce_all.py` reports every check whose inputs are missing as SKIPPED. Run the caching scripts first.

---

## 8. Licences

* **Code in this repository**: MIT Licence (see [LICENSE](LICENSE)). Copyright (c) 2026 Pritam Chakraborty and Anjan Bandyopadhyay.
* **Third-party code and data**: see [NOTICE](NOTICE). The chain coder in `baselines/yang2026/` is copyright (c) 2026 InterDigital, BSD 3-Clause, and may be subject to patent rights.
* **Datasets** are used under their own research licences and are not redistributed, apart from a small number of nuScenes sample images used for visual inspection (CC BY-NC-SA 4.0, © Motional).

---

## 9. Citation

The manuscript is under review. Until it is published, please cite the code release:

```bibtex
@misc{chakraborty2026semanticmaps,
  author       = {Chakraborty, Pritam and Bandyopadhyay, Anjan},
  title        = {Frame-Independent Coding of Semantic Segmentation Maps for {V2X}: Code and Per-Frame Results},
  year         = {2026},
  howpublished = {\url{https://github.com/Pritamresearch/Frame-Independent-Coding-of-Semantic-Segmentation-Maps-for-V2X}},
  note         = {Release v1.2-paper}
}
```

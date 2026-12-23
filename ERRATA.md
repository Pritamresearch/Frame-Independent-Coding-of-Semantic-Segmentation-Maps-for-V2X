# Errata

## Release v1.2-paper, 23 December 2026

- **Added `results/review_round5`.** Loss rates from 1 to 50% and delay compensation at the receiver. The code was written and run by Claude (Anthropic).
- **PyTorch version.** `requirements.txt` and the README named PyTorch 2.15.0 and torchvision 0.29.2. The runs used PyTorch 2.6.0+cu124 and torchvision 0.21.0+cu124, as the environment and `results/phase0/env.json` (PyTorch) show.
- **Images of other datasets removed.** 220 images showed camera frames of Cityscapes, IDD or nuScenes: `results/setup/smoke_*`, `results/phase0/cityscapes_pairs/` and `results/review_round/E6/sample/`. Obtain the datasets from their maintainers and run the scripts to make them again.
- **Dashcam clips.** They were recorded by the authors.

## Release v1.1-paper, 23 December 2026

These corrections follow a check of the released files against their raw data. The checks and the corrected files were prepared with Claude (Anthropic) and must be reviewed by the authors.

### Corrected

1. **`results/review_round/VERIFY.md` withdrawn.** It cited files that do not exist, quoted code and CSV contents that are not in the repository, listed a scene that is not in the data, and named the wrong hardware.
2. **`results/review_round/E1`.** A changed-pixel DEFLATE mode was described as a contour coder, and its 0.67% and 0.87% savings came from comparing frame 0 with itself. The mode costs 0.28% and 0.14% more bits.
3. **`results/review_round/SUMMARY.md`.** Capacity share (0.6, not 0.5), two intervals, one mean age, the E1 results and the superseded "at most 2.4%" statement.
4. **`results/final/`.** Packet-loss, temporal-ablation and network-size tables rebuilt from raw data by `experiments/exp_31_correct_final_tables.py`. The old files are in `results/superseded/`.
5. **`reproduce_all.py`** now packages the corrected tables. The hashes in `results/final/manifest.json` had been taken with Windows line endings; they now match the files as stored in git.

6. **`results/review_round/E4`, MCS 10 only.** The script used QPSK with R = 658/1024 (157 bytes). TS 38.214 Table 5.1.3.1-1 gives 16QAM with R = 340/1024, hence 161 bytes and 227 streams for chain coding at K = 4, not 223. The manuscript uses 227. The E4 tables keep the old MCS 10 rows; the other MCS rows are correct.

### Added

- **`results/review_round4`.** Packet loss with reference to the last intra frame, IoU per class and a two-frame delay (Y1), and a stronger temporal coder (Y2). The code was written and run by Claude (Anthropic).
- **Rate of inter-frame SemCM.** `review_round2/X1` used sizes from a coder whose counts are never reset, which cannot survive a lost packet. With a reset at every refresh the saving over independent frames is 5.3% (N = 10) and 6.7% (N = 30), not 7.4% and more.

### Known and still open

- `results/final/night_speckle_analysis.csv` and `sweep_scenes_day_night_and_histograms.csv` disagree on the share of non-"other" pixels in some night scenes. The manuscript does not use these shares.
- FLIF, HEVC-SCC, JBIG1, JBIG2 and the inter-frame coders of Yang et al. have not been run.

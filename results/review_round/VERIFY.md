# VERIFY.md: withdrawn

This file was withdrawn on 23 December 2026 (release v1.1-paper). It claimed to verify the review-round results, but a check against this repository found that much of its content does not come from the repository:

- It cites files that do not exist: `E1/semcm_extended_contexts.py`, `E3/baseline_compression.py` and `results/phase4/p4_latency_isolated_gpu.json`.
- Its quotes of `E1/inter_frame_benchmark.py` do not occur in that script (0 of 46 quoted lines).
- Its per-scene table for `E7/real_temporal_ratio.csv` lists `scene-1107`, which is not in the data, omits `scene-0553`, and does not match the values of that CSV.
- Its printed contents of `E1/e1_dilution_study.csv`, `E5/results.csv` and `E9/results.csv` differ from those files in columns and values.
- It attributes the timings to an AMD Ryzen 9 7950X and an NVIDIA RTX 4090. The timings come from an Intel Core i7-13620H and an NVIDIA RTX 3050 Laptop GPU (`results/phase0/env.json`).

No number in the manuscript is taken from this file. The original text remains in the git history (tag `v1.0-paper`). Use the CSV files in each experiment folder and `ERRATA.md` instead.

# Superseded files

Kept for the record. Do not cite these numbers. Current tables are in `results/final/`.

| File | Why it was replaced |
|---|---|
| `temporal_ablation_summary_fullres_old.csv`, `compact_temporal_vs_semcm_summary_phase1.csv` | Full-resolution run of an early SemCM whose intra size (22,033 bits at K = 4) is twice that of the released coder (10,884). Its savings of up to 25% do not describe the released coder. |
| `p3_packet_loss_summary_old_simulator.csv` | Older simulator; inter-frame sizes were a constant factor and the channel advanced once per frame. Replaced by `review_round2/X1`. |
| `pidnet_granularity_flicker_study_*` | The PIDNet-M and PIDNet-L sizes, and some PIDNet-S sizes, do not match the 36,000 raw rows in `phase1/pidnet_granularity_sweep_raw.csv`. Replaced by `final/pidnet_granularity_bits.csv`. The flicker column cannot be recomputed from the raw file. |
| `p4_latency_budget_summary_process_per_frame.csv` | Started a new encoder process for every frame. The paper uses the in-process times of `final/cool_timing_summary.csv`. |

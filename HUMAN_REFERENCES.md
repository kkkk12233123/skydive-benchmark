# Human references for the heatmap

Each tile compares a run with a specific study group. No study here provides population norms for the full battery. A blue tile means a better value on the displayed metric. Differences in hardware, task difficulty, recruitment and scoring can change the result. Avoid combining colors into an overall rank or inferring a capture frame rate.

The report embeds only aggregate reference values. Viewing the map requires no connection. Opening a source link visits the publisher. Local human and agent baselines remain separate.

## Reading the comparisons

The [usual trial exclusions and timing filter](METHODS.md) apply first. The study view uses go trials in the conditions below. For reaction times it shows the percentage shorter than the reference mean. For rates it shows the observed percentage minus the reference in percentage points. Missing conditions stay uncolored. Check the denominator, false alarms and full task results before interpreting a difference, especially with a short preset.

| Task | Human reference | Local calculation and limits |
|---|---|---|
| 01 Simple | [Woods et al. (2015), Experiment 1, Table 2](https://doi.org/10.3389/fnhum.2015.00131) · 1,469 adults aged 18–65 · **230.8 ms** | Mean correct latency. Use the uncorrected visual reaction time. Pulse Lab includes no-go cues and different foreperiods. |
| 02 Choice | [Hülür et al. (2019), Study 2, Table 4](https://doi.org/10.5334/joc.66) · 153 students aged 16–20 · **357 ms** | Mean correct latency. The study used compatible left/right arrows, a custom keyboard and its own trial exclusions. Pulse Lab adds no-go cues. |
| 03 Flash | [Starrfelt et al. (2009), Experiment 1, Table 3](https://doi.org/10.1093/cercor/bhp059) · 9 controls · **98.9% estimated** | One masked digit at 50 ms. The study discouraged guessing and used a 500 ms mask. See the model below. |
| 04 Marked | [Arnell et al. (2006), Table 1, digits, dual T1](https://doi.org/10.3758/BF03195912) · 64 undergraduates · **96.1%** | Target identification at 100 ms per item. The study used 83 ms on and 17 ms blank, a red target, three choices and a second task. Pulse Lab uses a frame, ten choices and no blank. |
| 05 Recall | [Goryo (1970), Experiment I, Fig. 2](https://www.jstage.jst.go.jp/article/psycholres1954/12/3/12_3_131/_pdf#page=4) · 10 participants · **about 91%** | Visual reading of the open circle at 200 ms per digit, with no gap. Count matching digits regardless of order, consuming each occurrence once. Divide by five per trial. Early responses and timeouts score zero. The detailed table retains exact sequence accuracy. |
| 06 Static | [Dahl et al. (2021), low cognitive load](https://doi.org/10.3389/fpsyg.2021.676591) · 23 male students · **88.8%** | Hits among first shots within 860 ms. The original target subtended 0.65° at 12° eccentricity. Pulse Lab cannot reproduce the eye-tracking exclusions or target geometry. |
| 07 Moving | [Claypool et al. (2019), Juke!](https://doi.org/10.1145/3304109.3306232) · 54 participants · **58.6% reanalysis** | First-shot hits at 250 units/s within 2,500 ms. The reference pools different trajectories. See below. |
| 08 Wave | [Same Juke! sample](https://web.cs.wpi.edu/~claypool/papers/delay-motion/) · 54 participants · **51.0% reanalysis** | First-shot hits in the 1,000 ms block. The reference applies that deadline to individual trials. It lacks the continuous sequence, friendly targets and no-go decisions. |
| 09 First-person | [Listman et al. (2021), Gridshot, day 1](https://doi.org/10.3389/fnhum.2021.777779) · 7,174 Aim Lab players · **85.7%** | Stationary targets only, with relative motion detected in the block. Hits among valid first shots. Gridshot counts all shots, offers three targets and allows retries. |

For 01, include correct responses within 110–1,000 ms. For 02, include correct responses at or above 100 ms within the app deadline. These cutoffs can hide slow responses. Check the included count and the full latency distribution.

For 03–05, accept item durations within 5% of the specified value to allow for refresh timing. Use the recorded rate when available, otherwise the nominal frame duration. For 06 and 09, shots outside the specified conditions and trials without a shot do not enter the denominator. A run with no qualifying shots receives no score. For 07 and 08, missed deadlines count as failures.

### Flash model

The [single-stimulus visual attention model](https://doi.org/10.3389/fnhum.2013.00519) gives a recognition probability of `1 − exp(−C × max(0, t − t₀))` with time in seconds. Substituting the control means for single digits, C = 119/s and t₀ = 0.0119 s, at t = 0.050 s gives 98.9%. This is a prediction from group parameters. The study did not report a measured group mean at that duration.

### Reproducing the two moving-target references

Use the [public game files](https://bitbucket.org/claypool/target-selection-datasets/src/576f4fe9c04adce8a3689c7d855661281b8d0ef7/juke/game/) from the [WPI archive](https://web.cs.wpi.edu/~claypool/papers/selection-datasets/). The first 54 of 56 files in filename order were available for this calculation. The final two requests were rate limited. Each included file contributes 50 moving trials after removing practice turns 1–3, stationary targets and trials with added lag. Zero added lag still includes system latency.

We rescaled the hit radius by display width (34 / 1,200 × 1,920 = 54.4 pixels). This is a proxy for target size. The original experiment measured distance to the target and used different movement physics. Both tiles reuse the same 2,700 trials and are correlated. Each participant has equal weight. To reproduce the counts, run this Python snippet in the archive's `juke/game` directory.

```python
import csv
from pathlib import Path

files = sorted(Path(".").glob("output_final_*.txt"))[:54]
assert len(files) == 54
rows = []
for file in files:
    with file.open(newline="") as stream:
        trials = [r for r in csv.DictReader(stream, delimiter="\t")
                  if int(r["turn"]) > 3 and float(r["lag"]) == 0
                  and float(r["targ_dist_trvl"]) > 0]
    assert len(trials) == 50
    rows.extend(trials)
for limit in (2500, 1000):
    hits = sum(float(r["dist"]) <= 54.4 and float(r["elapsed"]) <= limit for r in rows)
    print(hits, len(rows))  # 1582 / 2700 and 1376 / 2700
```

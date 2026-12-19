# Measurement protocol v1

## Design

Use the same Windows machine, monitor, display mode, window geometry, device settings and language for each pair. Record monitor model, refresh setting, display scaling, pointing device, polling rate, Skydive version, network conditions and interruptions separately. Recheck the two speed labels whenever switching systems. Different participants need different IDs. Labels are self-reported. The app does not authenticate the operator or enforce visual-only access.

Pick the primary outcome and conditions before collecting data. Try a short run to find a useful range, then repeat a fixed condition on fresh trials. Counterbalance human-first and agent-first sessions. For reports across people, use a person or a session as the sampling unit. Repeated clicks from one person are correlated.

| Task | Practice / short / standard / precision | Design |
|---|---|---|
| 01 and 02 | 5 / 10 / 40 / 80 | 20% catch or no-go, 950–2850 ms random wait, 2500 ms limit. Choice balances both directions. |
| 03 to 05 | 1 / 4 / 16 / 40 per speed | 650–1250 ms random wait, then 1 or 5 digits, a 180 ms mask and a 7 s or 15 s answer window. |
| 06 | 3 / 8 / 32 / 64 | Start at the center, 500–1150 ms random wait, then a static target for up to 2000 ms. |
| 07 | 1 / 4 / 16 / 40 per speed | Same starting rule. Circular motion at 100, 250 or 500 logical units/s with an opposing decoy. |
| 08 | 5 / 10 / 40 / 80 per level | Blocks of 1500, 1000 or 600 ms opportunities, 20% no-go, speed 160 units/s. A 160 ms gap and 250 ms fixation separate opportunities. |
| 09 | 1 / 4 / 16 / 40 per speed | Camera-relative angular offsets, 90° horizontal field, 0.075° per raw count, 0, 12 or 25°/s, 3000 ms limit. |

Each non-practice run begins with two unscored attempts (five for waves). Standard and precision runs pause every 40 scored opportunities. Warm-ups and interrupted trials remain in the audit files. Quality failures get at most two replacements, except during continuous waves. Behavioral failures never trigger replacements. Manual resumption presents a fresh stimulus.

## Timing

The native app paces drawing using the active output's vertical blank on a worker thread and a two-buffer flip-sequential DXGI swap chain with maximum queue latency one. The display check discards an initial 350 ms, then estimates the median cycle. More than 10% of intervals outside ±40% of the median, a frequency outside 23–650 Hz, or a disagreement above 5% with an available DXGI cycle estimate blocks a run.

For a matched present ID the display estimate is `SyncQPCTime_ms + (PresentRefreshCount - SyncRefreshCount) × period_ms`. The input timestamp is sampled with QueryPerformanceCounter at Windows message dispatch. The report's strict filter requires estimates at the stimulus boundaries and, for digit tests, at item changes and response onset. Pre-stimulus failures remain in the denominator. Other records may use the software submission time for all boundaries of a trial. They are explicitly flagged. The immediate desktop summary includes these estimates. See [Microsoft's frame statistics](https://learn.microsoft.com/en-us/windows/win32/api/dxgi/ns-dxgi-dxgi_frame_statistics) and [flip model documentation](https://learn.microsoft.com/en-us/windows/win32/direct3ddxgi/dxgi-flip-model).

DXGI timestamps are estimates of frame scheduling. Display scan-out, capture position, panel processing, USB polling, event queues and remote inference can shift the result. A desktop agent may receive the image earlier than a human sees it. The left-edge patch marks stimulus onset at the center scan line and alternates for digit items. For absolute validation, use a photodiode or high-speed video with an independent input reference. Do not infer physical response precision from the number of decimal places in the files.

## Outcomes

- Reactions under 80 ms count as anticipations. A response on a no-go trial counts against restraint. Correct trials alone feed latency summaries. Counts include timeouts, wrong choices and premature responses.
- Digits are uniformly sampled with adjacent repeats suppressed. The marked position is chosen from positions 2–4. Holding frames equal the nearest integer to measured Hz divided by the requested rate. Duplicate holds collapse to one condition. Each exposure must have the expected refresh count where available and duration within the larger of 1.5 ms or 0.45 cycles of its target. Reported rates are measured digits divided by total stimulus time. Flash rates describe reciprocal exposure.
- For 03 and 04, a one-sided binomial test uses independent uniform guesses with probability 0.1, with Holm adjustment across speeds within a run. This null is a reference model. Partial visual information and sequence constraints can change guessing behavior. For 05, score exact sequence and matching positions separately. Unknown slots and unsubmitted responses earn no credit.
- The stable reading indicator requires at least 16 valid trials and a [Wilson 95% lower endpoint](https://www.itl.nist.gov/div898/software/dataplot/refman1/auxillar/propconf.htm) of at least 80% at each tested speed from the slow end. This is a conservative operational rule. It does not identify an internal capture rate. Hitting the fastest offered rate leaves the upper limit unknown.
- The playfield uses 1200 × 760 logical units. The 2D target radius is 34 with an orbital radius of 208. Target shots use the last available frame at input time, with a separate flag for missing timing. Only the first shot can hit. A pre-cue departure from the central start circle counts as an error. Movement onset uses a 5-unit displacement. Moving tasks reject atypical intervals outside 0.35–1.65 cycles or nonconsecutive observed refreshes. Raw mouse events are restricted to the active first-person stimulus. Without relative input, compatibility is unresolved.
- Rate intervals are condition-wise Wilson intervals. Quantiles use linear interpolation. The median interval uses binomial order statistics and is omitted for fewer than six successes. Missing or irregular frames can correlate with difficult trials. Check exclusions, especially when coverage falls below 90%, and compare both timing filters. The local reference group uses each human ID's latest matching qualifying simple-reaction session with ≥20 go and ≥5 no-go trials, ≥90% hits and ≤10% false alarms. Apply the same criteria to the agent.

The 80 ms, 80%, 90% and other quality thresholds are project choices. They are not population norms. A shooter score is conditional on this task, input mechanism, target size, speed and time budget.

## Reading the comparison report

The report reads the optional `provider` label from `session.json`. Older agent sessions default to Skydive. A matched pair requires two distinct, completed, non-practice runs with the same task, client dimensions, GPU, rendering mode, condition set and repetition preset. Calibrated refresh rates must agree within 1% of the lower rate. A different repetition preset allows a descriptive comparison with a warning. Other mismatches produce separate charts.

The time plot uses successful go trials in trial order. Misses and samples removed by the timing filter create gaps. Multi-condition plots use equally spaced conditions with nominal rates derived from refresh rate and hold frames. The tables retain the measured rates. Cumulative success divides successes so far by eligible go trials so far.

The heatmap is descriptive. For each column, the selected run supplies its own task, and the latest complete non-practice run supplies each other task for the same participant ID, agent name and, for Skydive, speed labels. Both chart and map follow the timing filter. Missing conditions and unsupported relative input preclude a color score.

- **Published human reference (default).** [Study-specific rules](HUMAN_REFERENCES.md) select the relevant subset of trials and outcome for each task. Reaction times use the mean. The local matching and aggregation rules below apply only to the other references.
- **Local human reference.** Average one value per other human ID, using the latest eligible observation per ID. This small local sample is separate from the stricter simple-reaction comparison described above.
- **Agent reference.** Average all eligible runs of the chosen agent with earlier local start timestamps than the cell's run, across IDs and speed settings. Names are trimmed and matched case-insensitively. A listed name alone supplies no measurements.
- **Eligibility.** Apply the same task, display and condition checks as for pairs. A preset difference is flagged. Use the arithmetic mean of run values, giving each included run equal weight.
- **Direction.** For simple and choice reactions, compare the median successful time using `100 × (reference − observed) / reference`. For the other tasks use the success rate difference in percentage points, with exact matches for recall and first-shot hits for shooting. Positive is blue and negative is red. At one decimal place, zero is neutral and magnitudes over 10 and 25 increase color intensity. The shades are visual guides. Check denominators, false alarms and confidence intervals before drawing conclusions.

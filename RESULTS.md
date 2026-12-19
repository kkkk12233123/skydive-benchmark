# Skydive on Windows benchmark results

On December 19, 2026, Skydive reacted to simple screen cues in about half a second and hit every stationary target in the short run. It hit only 1 of 12 moving targets and none of 24 targets in the continuous task. The click coordinates in the continuous task matched where the target had been about half a second earlier.

## Setup and timing quality

- One run per task on Windows, using the short preset. The nine Skydive runs contain 214 scored trials after excluding practice. One additional human simple-reaction run contained 10 scored trials.
- The sessions were labeled **Default** model speed and **Balanced** action speed. The display ran at approximately 59.95 Hz. These results describe the recorded setup and one round of tests.
- Display timestamps were available for the required trial boundaries in 185 of 214 trials. All 10 simple-reaction trials and 19 of 44 single-flash trials used drawing submission timestamps as a fallback. The tables identify both estimates where relevant.
- The full [measurement protocol](METHODS.md) describes trial selection, display timing, score definitions, and statistical criteria. The aggregate numbers below come from the local session files. The source logs are retained locally.

## Reaction time

| Task | Correct responses | False alarms | Mean | Median | 90th percentile |
| --- | ---: | ---: | ---: | ---: | ---: |
| Simple visual cue to click (submission timing) | 8/8 | 0/2 | 523 ms | 522 ms | 616 ms |
| Arrow direction to keypress (display timing) | 8/8 | 0/2 | 512 ms | 494 ms | 591 ms |

One human simple-reaction run on the same PC and short preset had a **212 ms median** across 8 correct responses. Skydive took about **2.5 times as long** by the median. The human clicked on both no-go trials (2/2 false alarms), while Skydive waited on both. That difference may reflect different response strategies. The human trial boundaries had display timestamps and the Skydive simple run used drawing submission times. The comparison is descriptive and comes from one run per participant.

Skydive simple reactions ranged from 388 to 721 ms. For broader context, Woods et al. measured a mean of 231 ms in 1,469 adults aged 18–65 using their own hardware and protocol. The Skydive result includes screen delivery, processing, action, and Windows input handling. Estimating a human percentile would require more matched human sessions. [Woods et al. (2015)](https://www.frontiersin.org/journals/human-neuroscience/articles/10.3389/fnhum.2015.00131/full)

## Reading briefly displayed digits

The rate for the single-flash task is the reciprocal of one digit's exposure time. For the other two tasks it is the actual presentation rate of a five-digit stream. The recall score counts only digits entered in the correct positions.

| Approx. digits/s | Single flash with display timestamps | Single flash including fallback | Correct marked digit | Exact five-digit recall | Mean correct positions out of 5 |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 2 | 2/2 | 4/4 | 2/4 | 3/4 | 4.00 |
| 3 | 2/2 | 4/4 | 3/4 | 2/4 | 4.25 |
| 4 | 2/2 | 3/4 | 3/4 | 3/4 | 4.75 |
| 5 | 2/2 | 3/4 | 4/4 | 0/4 | 2.50 |
| 6 | 1/2 | 1/4 | 3/4 | 0/4 | 2.75 |
| 8.6 | 1/3 | 2/4 | 1/4 | 0/4 | 1.75 |
| 10 | 0/2 | 2/4 | 3/4 | 0/4 | 0.50 |
| 15 | 2/3 | 3/4 | 2/4 | 0/4 | 0.00 |
| 20 | 1/3 | 1/4 | 0/4 | 0/4 | 0.25 |
| 30 | 1/2 | 1/4 | 0/4 | 0/4 | 0.00 |
| 60 | 0/2 | 0/4 | 0/4 | 0/4 | 0.00 |
| **Total** | **14/25** | **24/44** | **21/44** | **8/44** | **1.89** |

- **Best complete-sequence result.** At about four digits per second (250 ms per digit), three of four sequences matched exactly. At five digits per second, the four scores were 1, 4, 4, and 1 correct positions. The previously reported four-of-five result therefore occurred twice under a similar presentation rate, with an average of 2.5 in this run. The original report may have used different scoring and settings. [Published account of the X experiment](https://eu.36kr.com/en/p/4114212328785665)
- **One digit in a faster stream.** At about ten digits per second (100 ms per digit), Skydive identified the marked digit in 3 of 4 trials. That rate exceeded the uniform 10% guess benchmark under the app's one-sided binomial test with Holm correction across the tested rates (adjusted *p* ≈ 0.037). The condition-wise Wilson 95% interval was roughly 30–95%. At approximately 20, 30, and 60 digits per second, the marked-digit score was 0 of 12 combined.
- **What the rate measures.** Four trials per rate are enough to show examples of success and failure. The app's stable reading criterion requires at least 16 valid trials per rate. The device refresh rate describes stimulus presentation. Skydive's internal capture and processing rates remain unknown. These tasks measure whether the participant can report short presentations, which also depends on attention, memory, and task instructions. [Protocol and scoring](METHODS.md)

## Shooter tasks

| Task | First-shot hits | Details |
| --- | ---: | --- |
| Static target, direct click | 8/8 | Median hit time 539 ms. Median distance from target center was 0.5 logical units. |
| Moving target, direct click | 1/12 | 1/4 at 100 units/s, 0/4 at 250 units/s, and 0/4 at 500 units/s. |
| Continuous targets | 0/24 | 0/8 at each deadline (1,500, 1,000, and 600 ms). All six no-go trials were correctly withheld. |
| First-person aim and fire | 4/12 | 4/4 when stationary and 0/4 at each moving speed (12°/s and 25°/s). Relative mouse input was detected on all 12 trials. |

For each of the 18 in-time misses in the continuous task, the click was compared with the target center in all earlier displayed frames of that trial. The closest frame was a median of **497 ms before the click**. All 18 clicks would have landed inside the target at their respective closest frames. At click time the median error was 78 logical units, more than twice the target radius of 34. This retrospective comparison estimates when the target was closest to the click. Capture, inference, and input each contribute to the observed delay.

The test shows successful pointing at stationary objects and successful first-person aim and fire at stationary targets. The large drop for moving targets suggests that games with slow or untimed actions are a better fit for the tested setup. Tracking a moving target accurately enough for repeated hits was the main limitation. Commercial game play, navigation, tactics, and simultaneous movement and aiming remain untested.

## Scope of the conclusions

The clearest results are the roughly half-second response to simple screen cues and the gap between stationary and moving targets. Recognition at a specific speed, comparisons with people, and generalization to other speed settings need more sessions. This report publishes aggregate results only. The local HTML report and its trial, frame, and input logs contain the underlying measurements.

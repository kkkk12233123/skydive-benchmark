# Evidence behind Pulse Lab

Reviewed 19 December 2026. The question is how reliably Skydive on Windows can report brief visual changes and complete time-limited actions relative to people using the same tasks. No controlled Windows study establishing its human percentile, capture frequency or competitive shooter performance was identified in this search.

## What has been reported

[OpenAI's announcement](https://openai.com/index/meet-skydive/) compares the delay from new visual information to a click against its earlier computer-use interface. The reported 17× and 26× factors use that software baseline. Neither factor establishes absolute human reaction time. The [Windows and Mac instructions](https://help.openai.com/en/articles/20001745-using-skydive-on-mac-and-windows) describe model speed and action speed as separate settings. Pulse Lab records both.

A [Christian Sparks post on X](https://x.com/csparks1919/status/2132942884378972233) appears to match the rapid-number example. Direct access to X was unavailable. The [secondary account of the test](https://eu.36kr.com/en/p/4114212328785665) describes recalling four of five numbers presented in one second, an estimate of 3–5 distinct updates per second and an example click at 502 ms. The article also describes a sub-500 ms result, which is inconsistent with that example. Trial counts, frame logs, sampling phase, errors and Windows replication were unavailable. The values motivate test conditions only. They do not establish the service's internal video rate.

## What the studies change

| Evidence | Implication for this benchmark |
|---|---|
| Woods et al. [1] measured a mean of 231 ms in 1,469 adults aged 18–65 in experiment 1. The hardware-corrected estimate was 213 ms. | Their paradigm, equipment and mean differ from this app. Keep local baselines and avoid subtracting a universal latency constant. |
| Bridges et al. [2] found differences across experiment software and platforms using external timing measurements. Plant et al. [3] describe independent validation. | Log the display and input paths separately. Use an optical reference before claiming physical accuracy. |
| Goryo [4] varied five-digit presentation rates in small samples of 5–10 subjects. Correctness depended on serial position. | Report position-wise accuracy and exact sequence matches. A missed middle digit should remain visible in the results. |
| Kimata et al. [5] separated presentation rate and duration in a rapid serial visual presentation experiment. Faster rates impaired second-target performance under their conditions. | Test a masked flash and a marked item in a stream separately. Attention, masking and memory can each limit a score. |
| Claypool et al. [6] studied 56 people selecting moving targets. Motion and delay affected speed and accuracy. Liu and Claypool [7] studied selection in a bespoke first-person shooter. | Keep static, moving and first-person aim separate. Report the hit rate over *all* opportunities along with successful-shot times. |

These studies concern human observers or measurement tools. They provide methods and context. Their numerical results cannot calibrate Skydive. As a separate agent benchmark, [VideoGameBench](https://arxiv.org/abs/2505.18134) (Zhang et al., 2025) compares real-time play with paused environments. Its latency concerns motivate keeping the clock running during shooting and postponing digit responses until the stream ends. It predates Skydive.

## Interpretation

A good single-flash score accompanied by weak sequence recall leaves several explanations, including order memory, attention and output formatting. A fast click with poor moving-target accuracy points to a problem downstream of simple detection. If no relative input reaches Windows during a first-person run, first check control compatibility. No single result measures game strategy, navigation, multi-key coordination or a player's rank.

## Studies

1. Woods et al. (2015). [Factors influencing the latency of simple reaction time](https://scispace.com/papers/factors-influencing-the-latency-of-simple-reaction-time-5c3ggqyiet).
2. Bridges et al. (2020). [The timing mega-study: comparing a range of experiment generators, both lab-based and online](https://scispace.com/papers/the-timing-mega-study-comparing-a-range-of-experiment-289p3c6vwm).
3. Plant et al. (2004). [Self-validating presentation and response timing in cognitive paradigms: how and why?](https://scispace.com/papers/self-validating-presentation-and-response-timing-in-ctc6maupme).
4. Goryo (1970). [The serial position effect in visual processing of digits presented in rapid succession](https://scispace.com/papers/the-serial-position-effect-in-visual-processing-of-digits-11k32peiqu).
5. Kimata et al. (2023). [The temporal cost of deploying attention limits accurate target identification in rapid serial visual presentation](https://scispace.com/papers/the-temporal-cost-of-deploying-attention-limits-accurate-3f94nwhu).
6. Claypool et al. (2020). [The Impact of Motion and Delay on Selecting Game Targets with a Mouse](https://scispace.com/papers/the-impact-of-motion-and-delay-on-selecting-game-targets-tapxqg0gii).
7. Liu and Claypool (2023). [The Impact of Latency on Target Selection in First-Person Shooter Games](https://scispace.com/papers/the-impact-of-latency-on-target-selection-in-first-person-19huv2t3).

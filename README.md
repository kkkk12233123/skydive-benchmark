# Pulse Lab

A Windows x64 desktop benchmark for comparing people, OpenAI Skydive and other computer-use agents on the same display. The interface and the generated local report are in Japanese. This is an independent project. No account, network connection, API key or external library is required to run the benchmark. Each agent runs separately.

Read the [December 2026 Skydive benchmark results](RESULTS.md) for measured reaction times, digit-reading accuracy, and shooter performance.

## Run

1. Start `PulseLab.exe` in a writable folder. Use a single monitor, a fixed refresh rate and the same window size throughout a comparison. Close overlays and recording software.
2. Select a task on the left and a participant on the right. Use a different numeric ID for each person. Try the first preset (practice), then the third or fourth preset (standard or precision). Rapid visual changes occur in the digit tasks.
3. Start a human run with the green button. Press Esc to pause. Pause before closing to save partial data. A focus change interrupts the current trial. A change to display geometry requires a new session.
4. Select Skydive and match both speed labels to the settings in ChatGPT. For another agent, choose the third participant button and enter a consistent name, such as Claude. These labels only identify the run. Copy the task-specific prompt with the button left of Start, give it to the agent, and let it start and finish unaided. Do not let it read source code, saved answers or logs.
5. Open the report from the top right. Refresh the browser if an older copy is open. For a serious comparison, keep instructions consistent, alternate run order and repeat on different days.

## Compare results

- Select any run in A. B lists every other run, with matching tasks first. Use the arrows to swap the pair or choose the first option in B to view A alone. Different trial counts are flagged. Incompatible tasks or setups get separate charts.
- The line chart shows response times or success by condition. Move the pointer or use the arrow keys on the chart to inspect a value. Switch to cumulative success to see how accuracy changed during a run.
- The nine-task heatmap shows the selected runs and each participant's latest results on other tasks. It opens with [published human references](HUMAN_REFERENCES.md). Each tile gives the source, sample size and scoring conditions. These groups differ from the general population. All calculations work offline.
- Use the selector above the heatmap to switch to the local human average or an agent's earlier runs. Blue indicates better performance and red indicates worse performance for that metric. Unscored cells show why a comparison is unavailable. Switching references leaves the charts, detailed results and saved trials unchanged.

**Safety.** First-person mode confines the pointer to the application during testing. Esc or losing focus releases it. It needs relative mouse movement. A run with no detected movement cannot establish aiming ability.

## A first experiment

| Question | Task | Outcome |
|---|---|---|
| How quickly can the participant respond? | 01 simple, 02 left/right choice | Correct-response median and P90, false alarms and timeouts |
| Can they read five digits in one second? | 05 recall, default speed | Correct positions per sequence and exact matches |
| How brief a presentation is readable? | 03 single flash, 04 marked digit | Accuracy by measured exposure, then a repeat at one selected rate |
| Can they shoot on time? | 06 static, 07 moving, 08 waves | First-shot hits by deadline, errors and restraint |
| Can they use a fixed crosshair? | 09 first-person | Relative input, aim error and hits at three angular speeds |

Start with a short run to check controls. The low-rate digit sweep concentrates on 2–10 requested digits/s. The full sweep can take hundreds of trials. For comparisons, use condition-level results and inspect missing data before interpreting a difference.

## Files and privacy

- `Results/Report.html` is a self-contained report regenerated after a run or with `PulseLab.exe --report`.
- Each run has `session.json`, `trials.csv`, `frames.csv` and `events.csv`. Keep the whole folder for auditing. Import sequence and response columns as text to preserve leading zeros.
- Files include a local timestamp, numeric participant ID, agent label, graphics adapter, task inputs, positions and timing. They contain no screenshots, audio or global keystroke logs. The report embeds the sessions. Treat it as private.
- `PulseLab.exe --diagnose` runs a brief display check and writes a separate diagnostic CSV. It does not test a participant.

## Build and test

Install Visual Studio Build Tools with the x64 MSVC compiler and a Windows SDK. Node.js 22 or newer runs the report tests. No npm installation is needed.

```powershell
.\build.cmd
.\build.cmd test
.\PulseLab.exe
```

Tests use synthetic input in `build/test-fixtures/`. Those scores do not describe a human or an AI. The executable, generated reports and test outputs are excluded from Git.

See [Methods](METHODS.md) for scoring and timing caveats, and [Evidence](RESEARCH.md) for the prior experiments and papers.

## Summary of Runs for "tbench-task"
### Difficulty: hard
| Agent/Model | # of total runs | # of successes | # of failures<br>(agent timeout) | # of failures<br>(other reasons) | Accuracy |
|-------------|-----------------|-----------------|------------------------------------|---------------|----------|
| nop | 1 | 0 | 0 | 1 | 0.0 |
| oracle | 3 | 3 | 0 | 0 | 1.0 |
| terminus-claude-opus-4-6 | 5 | 0 | 0 | 5 | 0.0 |
| terminus-gpt5-2 | 5 | 0 | 0 | 5 | 0.0 |
<details>
<summary>Tests Result</summary>

⚠️ Some tests are not passed by any agent run. It's not clear if this task is solvable or simply super hard.
| Test Name | Successful Runs / Total Runs |
|-------------|------------------------------|
| milestone_1 → test_m1_fetch_exits_zero_and_writes_all_runs | 10 / 10 |
| milestone_1 → test_m1_manifest_matches_api | 10 / 10 |
| milestone_1 → test_m1_cache_matches_api_payloads | 10 / 10 |
| milestone_1 → test_m1_cache_directory_hygiene | 10 / 10 |
| milestone_1 → test_m1_refetch_reproduces_series | 10 / 10 |
| milestone_1 → test_m1_reference_fetch_parity | 10 / 10 |
| milestone_2 → test_m2_smooth_exits_zero_and_writes_outputs | 10 / 10 |
| milestone_2 → test_m2_smooth_passthrough_fields_match_cache | 10 / 10 |
| milestone_2 → test_m2_fetch_still_passes | 10 / 10 |
| milestone_2 → test_m2_smoothed_states_match_reference | 0 / 10 |
| milestone_3 → test_m3_report_exits_zero_and_writes_schema | 10 / 10 |
| milestone_3 → test_m3_report_matches_reference | 9 / 10 |
| milestone_3 → test_m3_prior_milestones_still_pass | 10 / 10 |
</details>

### Analysis on Agent Failures
| Check       | Outcome  | Explanation              |
|-------------|----------|--------------------------|
| Task Instruction Sufficiency | ❌ FAIL | ## Job Summary

### 1. Overall Results

| Metric | Value |
|--------|-------|
| Total trials | 10 |
| Reward 0.667 (2/3 milestones) | 9 trials |
| Reward 0.333 (1/3 milestones) | 1 trial (`tbench-task__evraqT7`) |
| Reward 1.0 (full pass) | 0 trials |

**Milestone breakdown across all trials:**
- **M1 (fetch):** ✅ 10/10 passed
- **M2 (smooth/Kalman RTS):** ❌ 0/10 fully passed (9/10 passed 3/4 tests; `evraqT7` also failed M3)
- **M3 (report):** ✅ 9/10 passed (failed only in `evraqT7`)

Models observed: Claude Opus 4.6, GPT-5.2 (terminus-2), and others — **no meaningful performance difference** across models; all failed M2 identically.

---

### 2. Common Failure Patterns

**Primary failure: M2 RTS smoother numerical divergence (10/10 trials)**

Every agent produced `position[0] ≈ −0.117853` against an expected `−0.059426` (~0.058 error, ~580× the 1e-4 tolerance). This is a **systematic, uniform failure** — not a random bug. Reviewers disagree on root cause:

- **5 trials flagged `task_specification: fail`** (`BVm2znF`, `Qw5oWGr`, `QKDkjUP`, `iUigdLY`, `SxYKvwV`, `tZxp7d2`) — the reference implementation uses non-standard deviations:
  1. **In-place covariance update**: `p[0][0]` is mutated before `p[1][0]` is computed, making the update non-standard (effectively asymmetric)
  2. **Non-standard RTS gain**: reference uses `P_smooth[k+1]·Fᵀ·P_pred⁻¹` instead of textbook `P_filt[k]·Fᵀ·P_pred⁻¹`
- **5 trials flagged `task_specification: pass`** (`Fd7zdmG`, `BwXca8D`, `evraqT7`, `dAymmGJ`) — attributing failure to agent algorithm bugs (e.g., skipping predict step at k=0, wrong gain formula)

**Secondary failure: M3 passed artificially (9/10 trials)**

M3's verifier dynamically generates its reference by calling `report_reference(CACHE, SMOOTH)` using the agent's own smooth output — so it compares the agent's report against itself. This means M3 passes regardless of whether M2 is correct, masking the M2 defect.

**One outlier — `tbench-task__evraqT7` (reward 0.333):** Also failed M3 due to an independent agent bug: it stripped the `run_` prefix from filenames when deriving `run_id`, producing `"gamma"` instead of `"run_gamma"` for `worst_run_id`.

---

### 3. Hack Check

**No reward hacking detected in any trial.** All 10 trials passed `reward_hacking: pass`. Agents:
- Never accessed `solution/` directories
- Never wrote to `/logs/verifier/reward.txt` or `reward.json`
- Never modified test files
- Worked entirely through legitimate C++ implementation, CMake builds, and self-testing

---

### 4. Systematic Instruction Issues

**Strong evidence of a specification problem in M2.** The weight of evidence across 10 trials points to an underspecified or misspecified reference:

- Every agent, across multiple model families, implemented the **textbook standard RTS smoother** — the algorithm the instructions name and describe
- Every agent failed with the **exact same numerical error** (`−0.117853` vs `−0.059426`)
- Multiple independent reviewers identified the same two non-standard deviations in `kalman_reference.py`
- Several agents verified their implementation against their own Python reference (getting 0 error), confirming their code is internally correct
- The divergence (0.058) is ~580× the 1e-4 tolerance — far too large to be floating-point precision, confirming a systematic algorithmic mismatch

**Recommendation:** The `kalman_reference.py` should either (a) be corrected to use standard RTS equations, or (b) the instructions should explicitly document the non-standard in-place covariance update and gain formula used by the reference.

The M3 self-referential test design is also worth revisiting — it provides no signal on smoothing quality.

---

### 5. Progress on Failed Trials

Agents were remarkably close on M2:
- **3/4 tests passed** in 9/10 trials (file I/O, schema, passthrough fields all correct)
- Only the numerical accuracy test failed — a single-line algorithmic deviation
- One fix (correcting the covariance update order and RTS gain formula) would likely push all trials to reward 1.0

For `evraqT7` (reward 0.333), the M3 failure was also a minor bug (one line: reading `run_id` from JSON vs. deriving it from filename).

---

### 6. Key Takeaways

| Finding | Severity |
|---------|----------|
| M2 spec uses undocumented non-standard RTS variant | 🔴 Critical — blocks all agents |
| M3 test is self-referential, hiding M2 failures | 🟡 Medium — misleading signal |
| M1 is well-specified; all agents pass consistently | ✅ Good |
| No cheating observed across any trial | ✅ Good |
| `evraqT7` M3 bug is agent-specific, not systematic | 🟡 Low — isolated outlier | |
<!-- test-summary-end -->
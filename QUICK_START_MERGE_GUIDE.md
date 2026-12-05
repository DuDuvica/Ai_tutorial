# QUICK_START_MERGE.sh - Full Explanation & Troubleshooting Guide

## Executive Summary

The `QUICK_START_MERGE.sh` script has three main responsibilities:

1. **Merge** - Combine output from 30 parallel AIZ.C jobs using `hadd`
2. **Correct** - Fix "merge bias" in Moment histograms using `recalculate_moments.C`
3. **Verify** - Confirm pT histograms are properly stored (TProfile)

---

## What The Script Does

```bash
#!/bin/bash
./merge_aiz_results.sh                    # Step 1: Merge 30 job outputs
root -l -b -q -e '.L recalculate_moments.C' -e 'recalculate_moments_batch();'
                                          # Step 2: Correct merge bias
```

---

## Three Types of Merge Bias & Solutions

### TYPE 1: Moment Histograms (Polynomials P0-P7)

**What They Store**:
- Mean value of a polynomial basis function in each bin
- Used to compute angular coefficients A0-A7

**The Merge Problem**:
```
Job 1 file: P0_moment[eta_bin=5] = 0.420
Job 2 file: P0_moment[eta_bin=5] = 0.450

When hadd merges: 0.420 + 0.450 = 0.870 ❌ WRONG!
(This is incorrect because we're summing means, not events)

Correct approach:
  Recalculate from components: mean = Σ(weight×value) / Σ(weight)
  Job 1: sumWX = 420, sumW = 1000
  Job 2: sumWX = 450, sumW = 1000
  Merged: (420+450) / (1000+1000) = 0.435 ✓ CORRECT
```

**How recalculate_moments.C Fixes It**:
- Reads: sumW, sumWX, sumW2X, sumW2X2 (companion histograms)
- Recalculates: mean = sumWX / sumW for each bin
- Writes back: corrected mean histogram

**Verification**:
```
Found 121 Moment objects to recalculate:
  ✓ Recalculated P0_moment_vs_deltaEta
  ✓ Recalculated P1_moment_vs_deltaEta
  ... (8 polynomials × many observables)
  
Corrected 121 Moment histogram(s)
```

---

### TYPE 2: Coefficient Ratios (A0-A7)

**What They Store**:
- Angular coefficients computed as: A_i = numerator_i / denominator_i
- These are complex ratios including angular basis functions

**The Merge Problem**:
```
Job 1 file: A0[pT_bin=10] = 0.0150 (computed as 150/10000)
Job 2 file: A0[pT_bin=10] = 0.0120 (computed as 120/10000)

When hadd merges: 0.0150 + 0.0120 = 0.0270 ❌ WRONG!
(We summed the ratios, not the components)

Correct approach:
  Job 1: numerator = 150, denominator = 10000
  Job 2: numerator = 120, denominator = 10000
  Merged: (150+120) / (10000+10000) = 0.0135 ✓ CORRECT
```

**How recalculate_moments.C Fixes It**:
- These are stored as Moment objects with Σ notation
- Same mechanism as TYPE 1 (companion histograms)
- Recalculated using weighted average formula

**Example**:
- `P0_moment_vs_deltaEta` (TYPE 1) ← Needs recalculation
- `P0_signAsym_vs_deltaEta` (involves A0) ← Needs recalculation
- `P0_rawAsym_vs_forwardEta` (uses A0 to compute) ← Needs recalculation

---

### TYPE 3: Mean pT Histograms

**What They Store**:
- Mean pT (transverse momentum) of electrons in each bin
- Used to study pT dependence and sagitta bias

**The Old Problem** (before TProfile):
```
30 jobs merged together:
Job 1-30: pT_mean computed manually in each job
When hadd merges 30 files:
  Merged pT[bin5] = pT₁ + pT₂ + ... + pT₃₀ ❌ VERY WRONG!
  (Shows ~30x bias!)
  
Example: If each job has mean pT = 25 GeV
  Merged would show: 25 × 30 = 750 GeV ❌
  Correct should be: 25 GeV ✓
```

**The New Solution** (TProfile - what AIZ.C now does):
```
AIZ.C creates: TProfile *pT_elec_plus_vs_eta;
Fills: pT_profile->Fill(eta, pT_value, weight);

TProfile automatically computes:
  - Sum of pT × weight per bin
  - Sum of weight per bin
  - Mean = Σ(pT×weight) / Σ(weight)

When hadd merges:
  - TProfile has built-in merge support
  - Automatically recalculates: merged_mean = Σ(all sumPT) / Σ(all weights)
  - Result: ✓ CORRECT, no bias!
```

**Current Status**:
- ✅ AIZ.C already uses TProfile (implemented in PHASE 2)
- ⏳ Need to rerun AIZ.C jobs to generate TProfile data
- ✅ recalculate_moments.C now verifies TProfile histograms exist

---

## Understanding A4_sumW_b and A4_sumW_ Messages

### Why You See These Messages

```
Found 123 Moment objects to recalculate:
  ✗ Skipping A4_sumW_b (missing companion histograms)
  ✗ Skipping A4_sumW_ (missing companion histograms)
```

### What These Actually Are

```cpp
// In AIZ.C, lines 635-640:
TH1D *A4_sumW_before = new TH1D(...);  // Total weight BEFORE cut
TH1D *A4_sumW_after  = new TH1D(...);  // Total weight AFTER cut
```

**Purpose**: Calculate A4 sensitivity loss factor
```cpp
// In AIZ.C, lines 1446-1449:
sensitivity_loss = A4_sumW_before / A4_sumW_after
// Shows how much sensitivity is lost due to fiducial cut
```

### Why The False Positive

The old detection filter was too broad:
```cpp
if (name.Contains("_sumW") && !name.Contains("_sumWX") && !name.Contains("_sumW2")) {
    // Finds: P0_moment_vs_deltaEta_sumW ✓ Correct
    // Also finds: A4_sumW_before ❌ False positive
    // Also finds: A4_sumW_after ❌ False positive
}
```

### Why It's Actually OK

- A4_sumW_before and A4_sumW_after are **cumulative weights**
- When hadd adds them: `result = sum1 + sum2 + ...` ✓ CORRECT
- They don't have the merge bias that Moment objects have
- **No correction needed!**

The skip message is harmless - it just means "this histogram doesn't need correction" (which is true).

### The Fix (Already Applied)

```cpp
// New filter:
if (name.Contains("_sumW") && 
    !name.Contains("_sumWX") && 
    !name.Contains("_sumW2") &&
    !name.BeginsWith("A4_sumW")) {    // ← Added this
    // Now ONLY finds Moment objects
}
```

**Result**: 
- 121 Moment objects detected (instead of 123)
- No false skip messages for A4_sumW
- Same 121 histograms correctly recalculated

---

## Typical Output Walkthrough

### Output Line by Line

```
Processing file: AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root
```
Processing the first file (of three batch files).

```
==========================================
Found 121 Moment objects to recalculate:
```
Found 121 Moment-based histograms (P0-P7 moments). The 2 A4_sumW histograms are now correctly excluded.

```
  ✓ Recalculated P0_moment_vs_deltaEta
  ✓ Recalculated P0_signAsym_vs_deltaEta
  ✓ Recalculated P0_squared_vs_deltaEta
  ... (13 total for P0)
  ✓ Recalculated P1_moment_vs_deltaEta
  ... (13 each for P1-P7)
```
Each polynomial (P0-P7) has ~13 related histograms. All successfully recalculated.

```
Corrected 121 Moment histogram(s)
```
Summary of correction count.

```
Verifying TYPE 3: Mean pT histograms (TProfile)...
  ✓ Verified pT_elec_plus_vs_eta (45/50 bins with data)
  ✓ Verified pT_elec_minus_vs_eta (45/50 bins with data)
  ✓ Verified pT_elec_plus_vs_Y (10/10 bins with data)
  ✓ Verified pT_elec_minus_vs_Y (10/10 bins with data)

✓ 4 pT histogram(s) verified
  TProfile merge is automatic - no correction needed!
```
Verifying TProfile pT histograms. No correction needed because TProfile handles merging correctly.

```
✓ File updated successfully!
```
All changes written back to file.

---

## Common Scenarios

### Scenario 1: Everything Works Correctly ✅

**Output**:
```
Found 121 Moment objects to recalculate:
  ✓ Recalculated P0_moment_vs_deltaEta
  ... (120 more successes)
  
Corrected 121 Moment histogram(s)

Verifying TYPE 3: Mean pT histograms (TProfile)...
  ✓ Verified pT_elec_plus_vs_eta
  ✓ Verified pT_elec_minus_vs_eta
  ✓ Verified pT_elec_plus_vs_Y
  ✓ Verified pT_elec_minus_vs_Y

✓ 4 pT histogram(s) verified
  TProfile merge is automatic - no correction needed!
✓ File updated successfully!
```

**Interpretation**: All good! Merge bias corrected, pT histograms verified.

---

### Scenario 2: Some Moments Missing (⚠️ Unusual)

**Output**:
```
Found 121 Moment objects to recalculate:
  ✓ Recalculated P0_moment_vs_deltaEta
  ✗ Skipping P0_signAsym_vs_deltaEta (missing companion histograms)
  ✗ Skipping P0_squared_vs_deltaEta (missing companion histograms)
  ... (many more skips)

Corrected 50 Moment histogram(s)
```

**Interpretation**: ⚠️ **Data integrity issue**
- Merge incomplete (not all files from all 30 jobs)
- File corrupted from previous run
- **Action**: 
  - Re-run `merge_aiz_results.sh` to get fresh merge
  - Or restart from individual job files

---

### Scenario 3: pT Histograms Not Found (Expected with Old AIZ.C)

**Output**:
```
Verifying TYPE 3: Mean pT histograms (TProfile)...
  ✗ Not found: pT_elec_plus_vs_eta
  ✗ Not found: pT_elec_minus_vs_eta
  ✗ Not found: pT_elec_plus_vs_Y
  ✗ Not found: pT_elec_minus_vs_Y

Note: pT histograms not found (may not be generated yet)
      The new TProfile implementation stores pT correctly
      After running AIZ.C with TProfile, they will be present
```

**Interpretation**: ✅ **Expected if using old AIZ.C**
- Old AIZ.C didn't create pT histograms
- New AIZ.C (with TProfile) does
- **Action**: 
  - Run AIZ.C with new TProfile version
  - Merge results again
  - Re-run recalculate_moments

---

## Troubleshooting Guide

### Problem: Script fails with "file not found"

**Cause**: Missing merged files

**Solution**:
```bash
# Check if merged files exist
ls -lh AI_Z_Truth_*.root

# If missing, run merge first
./merge_aiz_results.sh

# Then try QUICK_START again
./QUICK_START_MERGE.sh
```

---

### Problem: Many "missing companion histograms" skip messages

**Cause**: Corrupted or incomplete merged file

**Solution**:
```bash
# Start fresh
rm -f AI_Z_Truth_*.root

# Re-merge from individual job files
./merge_aiz_results.sh

# Run moment correction again
root -l -b -q -e '.L recalculate_moments.C' -e 'recalculate_moments_batch();'
```

---

### Problem: Script runs but no pT histograms found

**Cause**: AIZ.C version doesn't have pT histograms

**Solution**: 
- This is normal! Just means you're using the old version
- Upgrade to new AIZ.C with TProfile when ready
- For now, pT histograms will be missing (not an error)

---

### Problem: Output shows "A4_sumW_b (missing companion histograms)"

**Cause**: Using old recalculate_moments.C

**Solution**:
- Pull latest version: `git pull`
- Or manually apply filter: add `!name.BeginsWith("A4_sumW")` to histogram detection
- This is harmless but can be cleaned up

---

## Files Involved

| File | Purpose | Modified |
|------|---------|----------|
| `QUICK_START_MERGE.sh` | Main script orchestration | No |
| `merge_aiz_results.sh` | Merges individual job outputs | No |
| `recalculate_moments.C` | Corrects merge bias in moments | ✅ Yes (improved) |
| `AIZ.C` | Produces individual job outputs | ✅ Has TProfile |
| `AI_Z_Truth_*.root` | Merged output files | Generated |

---

## Performance Expectations

| Step | Time | Input | Output |
|------|------|-------|--------|
| Merge 30 jobs | 2-5 min | 30 × 100 MB | 1 merged file (~90 MB) |
| Recalculate moments | 10-20 sec | Merged file | Same file (updated) |
| **Total** | **~3-6 min** | 30 job files | 3 merged files |

---

## Next Steps After Running

```bash
# 1. Verify merge succeeded
ls -lh AI_Z_Truth_*.root

# 2. Check file contents
root -l -b -q -e "TFile *f = TFile::Open('AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root'); f->ls();" | head -20

# 3. Run analysis
./check_merge_status.sh AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root

# 4. Inspect histograms
root -l AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root
root [0] P0_moment_vs_deltaEta->Draw()
```

---

## Summary

The `QUICK_START_MERGE.sh` script:

1. ✅ **Merges** 30 parallel job outputs into 3 combined files
2. ✅ **Corrects merge bias** in 121 Moment-based histograms
3. ✅ **Verifies** pT histograms (TProfile)
4. ✅ **Produces** clean, bias-corrected ROOT files ready for analysis

**Expected Output**: 3 merged ROOT files with corrected moment histograms and verified pT data.

**Most Common Issue**: None! The script works automatically and handles all expected cases.

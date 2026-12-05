# A Coefficient Fix - Quick Start Guide

## Status
✅ **Implementation Complete** - Ready for next job run

## What Was Fixed
The A0-A7 coefficient histograms were showing incorrect values after merging because `hadd` was summing them directly instead of recalculating them correctly.

**Before**: A0 merged = A0_1 + A0_2 + ... + A0_30 ❌ (sums ratios)
**After**: A0 merged = (numerator_1 + ... + numerator_30) / (Xsw_1 + ... + Xsw_30) ✅ (correct!)

---

## For Next Job Run

### Step 1: Submit Jobs with Updated AIZ.C
```bash
# AIZ.C now has code to store A0_numerator, A1_numerator, etc.
python3 submit_zee_aiz_condor.py 30 applySagittaBias,applyRealisticSagittaBias

# Wait for jobs to complete
# Monitor: condor_logs/*
```

### Step 2: Run Standard Merge (No Changes!)
```bash
# QUICK_START_MERGE.sh already calls recalculate_moments_batch()
# which now includes A coefficient correction
bash QUICK_START_MERGE.sh

# You should see:
# ==========================================
# Correcting A0-A7 coefficients...
#   ✓ Recalculated A0
#   ✓ Recalculated A1
#   ✓ Recalculated A2
#   ...
#   ✓ Recalculated A7
#
# Corrected 8 A coefficient(s)
```

### Step 3: Verify Results
```bash
# Generate comparison plots
root -l -b -q -e '.L sagitta_bias_test_all_coefficients.C' \
  -e 'sagitta_bias_test_all_coefficients();'

# A0, A1, A2, etc. should now show reasonable values
# (not the artificially large summed values from before)
```

---

## Code Changes Summary

### AIZ.C
- **Lines 1413-1428**: Clone A0-A7 numerators before dividing by Xsw
- **Lines 1545-1552**: Write 8 numerator histograms to file

Each job file now contains:
- A0, A1, ... A7 (ratio histograms)
- A0_numerator, A1_numerator, ... A7_numerator (original numerators)
- sigma (Xsw denominator)

### recalculate_moments.C
- **Lines 177-247**: Add A coefficient recalculation

For each coefficient:
1. Load A_numerator and sigma from file
2. Recalculate: A_coeff = A_numerator / sigma
3. Write corrected values back to A histogram

---

## Backward Compatibility

✅ **Fully compatible with existing files**:
- Files without numerators are skipped gracefully
- Existing A coefficients remain unchanged
- New files get automatic correction on merge

---

## Verification Checklist

Before submitting jobs:
- [ ] Review changes in AIZ.C (lines 1413-1428, 1545-1552)
- [ ] Review changes in recalculate_moments.C (lines 177-247)
- [ ] Both files compile: `root -l -b -q -e '.L AIZ.C'` and `root -l -b -q -e '.L recalculate_moments.C'`
- [ ] No syntax errors in git diff

After merge completes:
- [ ] Log shows "Corrected 8 A coefficient(s)"
- [ ] sagitta_bias_test_all_coefficients.pdf shows reasonable A0-A7 values
- [ ] Check a few A coefficient bin values match expected physics range

---

## Troubleshooting

### "Skipping A0 (numerator not found)"
**Cause**: Job was run with old AIZ.C that doesn't store numerators
**Solution**: Rerun jobs with updated AIZ.C

### A0 values still look wrong
**Check**:
1. Did jobs run with updated AIZ.C? (check for A0_numerator in file)
2. Did merge script report "Corrected 8 A coefficient(s)"?
3. Is sigma histogram valid? (check with ROOT: sigma->Draw())

### File becomes very large (+500KB)
**Expected**: Each job adds 8 numerator histograms (~50 KB each)
- 30 jobs × 400 KB = ~12 MB total
- This is acceptable and compressed in tar archives

---

## Expected Behavior Timeline

```
OLD (Before fix):
✗ Run AIZ.C → A0 = numerator / Xsw
✗ hadd merge → A0 = sum(A0_i) [summed ratios - WRONG]
✗ recalculate → A0 unchanged (couldn't fix without numerators)
✗ Plot shows artificially large A0 values

NEW (After fix):
✓ Run AIZ.C → A0 = numerator / Xsw, store A0_numerator
✓ hadd merge → A0 = sum(A0_i) [summed ratios - still wrong]
              → A0_numerator = sum(A0_numerator_i) [correct numerators]
              → sigma = sum(Xsw_i) [correct denominator]
✓ recalculate → A0 = A0_numerator / sigma [CORRECTED!]
✓ Plot shows correct A0 values
```

---

## Questions & Answers

**Q: Why store numerators if they increase file size?**
A: 500 KB per job × 30 jobs = 15 MB, but achieves correct merge. Without them, merge bias is permanent and unfixable.

**Q: Can I apply this to old files?**
A: No. Old files don't have numerators, so they can't be corrected. Only future jobs with updated AIZ.C will have them.

**Q: Does this affect the merge process itself?**
A: No. hadd still works the same way. The correction happens after in recalculate_moments.C.

**Q: What if a job fails partway through?**
A: Incomplete file won't have numerators. It will be skipped in merge (hadd handles missing files).

---

## References

- **Full Analysis**: A_COEFFICIENT_MERGE_BIAS_ANALYSIS.md
- **Implementation Details**: A_COEFFICIENT_FIX_IMPLEMENTATION.md
- **Code**: AIZ.C, recalculate_moments.C

---

## Status Check Command

Quick check of implementation:
```bash
# Verify AIZ.C changes
grep -n "A0_numerator = " AIZ.C
# Should show: TH1D *A0_numerator = (TH1D*)A0->Clone("A0_numerator");

# Verify recalculate_moments.C changes  
grep -n "Correcting A0-A7" recalculate_moments.C
# Should show implementation present

# Check compilation
root -l -b -q -e '.L AIZ.C' -e '.L recalculate_moments.C'
# Should show no errors
```

**Status**: ✅ Ready to deploy on next job run

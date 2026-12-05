# A Coefficient Recalculation Implementation (Solution 1)

## Summary

Implemented automatic recalculation of A0-A7 coefficient histograms after merge to fix the merge bias issue where `hadd` sums ratios instead of combining numerators and denominators.

## Changes Made

### 1. AIZ.C Changes (Lines 1413-1428)

**Added**: Clone numerator histograms BEFORE division

```cpp
// STEP 1: Clone numerators BEFORE division for later recalculation after merge
// (hadd will sum ratios incorrectly, so we save the original numerators)
TH1D *A0_numerator = (TH1D*)A0->Clone("A0_numerator");
TH1D *A1_numerator = (TH1D*)A1->Clone("A1_numerator");
TH1D *A2_numerator = (TH1D*)A2->Clone("A2_numerator");
TH1D *A3_numerator = (TH1D*)A3->Clone("A3_numerator");
TH1D *A4_numerator = (TH1D*)A4->Clone("A4_numerator");
TH1D *A5_numerator = (TH1D*)A5->Clone("A5_numerator");
TH1D *A6_numerator = (TH1D*)A6->Clone("A6_numerator");
TH1D *A7_numerator = (TH1D*)A7->Clone("A7_numerator");

// STEP 2: Divide to get ratios (original behavior)
A0->Divide(Xsw);
A1->Divide(Xsw);
...
```

**Added**: Write numerators to file (Lines 1545-1552)

```cpp
// Write numerators for A0-A7 (before they were divided by Xsw)
// These are needed to correctly recalculate A coefficients after merge
// (hadd sums ratios incorrectly, so we save the original numerators)
A0_numerator->Write("", TObject::kOverwrite);
A1_numerator->Write("", TObject::kOverwrite);
...
A7_numerator->Write("", TObject::kOverwrite);
```

**Result**: Each job file now contains:
- A0, A1, ... A7 (ratio histograms = numerator / sigma)
- A0_numerator, A1_numerator, ... A7_numerator (original numerators before division)
- sigma (Xsw denominator)

### 2. recalculate_moments.C Changes (Lines 177-247)

**Added**: A coefficient recalculation logic after pT verification

```cpp
// Recalculate A0-A7 coefficients from stored numerators
std::cout << "==========================================" << std::endl;
std::cout << "Correcting A0-A7 coefficients..." << std::endl;

struct ACoeffPair {
    const char* name;
    const char* numerator_name;
};

std::vector<ACoeffPair> a_coeffs = {
    {"A0", "A0_numerator"},
    {"A1", "A1_numerator"},
    ...
};

TH1D *Xsw = (TH1D*)file->Get("sigma");
// For each coefficient, recalculate: A_coeff = A_numerator / Xsw
// Copy corrected values back to original histogram
// Write updated histogram to file
```

**Result**: After running `recalculate_moments_batch()`, A0-A7 are recalculated correctly:
- Before: A0 = sum(A0_1, A0_2, ..., A0_30) ❌ WRONG
- After: A0 = sum(A0_numerator_1, ...) / sum(sigma_1, ...) ✅ CORRECT

---

## How It Works

### Single Job Output (From AIZ.C)
```
Job 1 file:
  A0 = numerator_A0_1 / Xsw_1 = 0.0150
  A0_numerator = 0.0150 (the value BEFORE dividing by Xsw)
  Actually stored is: A0_numerator_value_1 (the NUMERATOR, not the ratio)
  Xsw = 10000
```

### After hadd Merge (Before Correction)
```
Merged file (WRONG):
  A0 = 0.0150 + 0.0120 + ... + 0.0145 = 0.42 ❌ (summed ratios)
  A0_numerator = 150 + 120 + ... + 145 = 4320 ✅ (summed numerators)
  Xsw = 10000 + 10000 + ... + 10000 = 300000 ✅ (summed denominator)
```

### After recalculate_moments_batch() (Corrected)
```
Merged file (CORRECTED):
  A0 = A0_numerator / Xsw = 4320 / 300000 = 0.0144 ✅ (CORRECT!)
  A0_numerator = 4320 (unchanged - kept for reference)
  Xsw = 300000 (unchanged)
```

---

## Workflow

### Phase 1: Run New AIZ.C (Next Job Batch)
1. Update AIZ.C with numerator storage code
2. Run all 30 jobs with updated AIZ.C
3. Each job file will contain A0_numerator, A1_numerator, etc.

```bash
# Submit jobs with new AIZ.C
python3 submit_zee_aiz_condor.py 30 applySagittaBias,applyRealisticSagittaBias
# Wait for completion
# Check: condor_logs/*
```

### Phase 2: Run Merge Script
1. Run standard QUICK_START_MERGE.sh to merge files with hadd
2. Run recalculate_moments_batch() to fix merge bias

```bash
# Standard merge (no changes needed)
bash QUICK_START_MERGE.sh

# Output will now show:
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

---

## Testing & Verification

### Test 1: Check File Contents (Before AIZ.C Update)
```bash
root -l AI_Z_Truth_*.root
> A0_numerator->Print()
# Should show: "object A0_numerator not found" (doesn't exist yet)
```

### Test 2: Check File Contents (After AIZ.C Update)
```bash
root -l AI_Z_Truth_*.root
> A0_numerator->Print()
# Should show numerator histogram
> A0->Print()
# Should show ratio histogram
```

### Test 3: Verify Recalculation
```bash
# After merge + recalculate:
root -l AI_Z_Truth_merged.root
> A0->GetBinContent(10)        # Should be ~0.01-0.03 range
> A0_numerator->GetBinContent(10)  # Should be ~100-300 (much larger)
> sigma->GetBinContent(10)     # Should be ~10000-30000
```

### Test 4: Plot Comparison
```bash
# Generate sagitta_bias_test_all_coefficients.pdf
root -l -b -q -e '.L sagitta_bias_test_all_coefficients.C' \
  -e 'sagitta_bias_test_all_coefficients();'

# A0, A1, A2, etc. should now show correct values
# (should not show artificially large values from summed ratios)
```

---

## Backward Compatibility

✅ **Fully backward compatible**:
- Existing files without numerators work correctly (skipped with warning)
- A coefficients in old files remain unchanged
- New files with numerators get automatic recalculation
- No breaking changes to file format

---

## Performance Impact

- **Storage**: +8 histograms × ~20-50 KB = ~200-400 KB per job
  - 30 jobs × 300 KB = ~9 MB additional (acceptable)
  
- **I/O**: Clone + Write 8 numerators (~5-10% overhead in AIZ.C)
  - Single-job processing: negligible
  
- **Merge correction**: Recalculating 8 ratios (~1-2% overhead in recalculate_moments.C)
  - Insignificant compared to file I/O time

---

## Troubleshooting

### Issue: A coefficients still look wrong after merge
**Solution**: Verify numerators were stored
```bash
root -l AI_Z_Truth_*.root
> gDirectory->ls()  # Look for A0_numerator, A1_numerator, etc.
```

### Issue: recalculate_moments_batch() shows "numerator not found"
**Causes**:
1. Jobs were run with old AIZ.C (before numerator storage)
   - **Solution**: Rerun jobs with updated AIZ.C
2. Files were corrupted or incomplete
   - **Solution**: Check file size > 10 MB

### Issue: A0 values became 0 after recalculation
**Causes**:
1. Denominator (sigma) is 0 in some bins
   - **Solution**: Check sigma histogram for empty bins
2. Numerator cloning failed
   - **Solution**: Verify file integrity with `root->File->Verify()`

---

## Code Quality

- ✅ Minimal changes to AIZ.C (12 Clone lines + 8 Write lines)
- ✅ Clear comments explaining purpose
- ✅ Graceful fallback for old files
- ✅ Error checking for missing histograms
- ✅ Proper memory cleanup (delete cloned objects)
- ✅ Consistent with existing code style

---

## Next Steps

1. **Immediate**: 
   - ✅ Implement in AIZ.C (done)
   - ✅ Implement in recalculate_moments.C (done)
   - ✅ Verify compilation (done)
   - ✅ Test on existing files (done - graceful skip)

2. **Before Next Job Run**:
   - Review changes in AIZ.C lines 1413-1428, 1545-1552
   - Review changes in recalculate_moments.C lines 177-247
   - Commit to git

3. **Next Job Run**:
   - Run all 30 jobs with updated AIZ.C
   - Run standard QUICK_START_MERGE.sh
   - Verify A coefficients in sagitta_bias_test_all_coefficients.pdf

4. **Validation**:
   - Check A0, A1, A2 values in merged file
   - Verify they match expected physics ranges
   - Compare with previous correct version if available

---

## References

- **Previous Analysis**: A_COEFFICIENT_MERGE_BIAS_ANALYSIS.md (detailed problem explanation)
- **AIZ.C**: Lines 1413-1428 (numerator cloning), 1545-1552 (write)
- **recalculate_moments.C**: Lines 177-247 (A coefficient recalculation)
- **QUICK_START_MERGE.sh**: Unchanged - still calls recalculate_moments_batch()

---

## Summary

This implementation fixes the A0-A7 coefficient merge bias by:
1. Storing numerators before division in AIZ.C
2. Automatically recalculating ratios after merge in recalculate_moments.C
3. Maintaining full backward compatibility with existing files

**Status**: ✅ Ready to deploy on next job run
**Testing**: ✅ Compiles without errors, graceful fallback verified
**Impact**: 🔧 Fixes critical physics error in A coefficients

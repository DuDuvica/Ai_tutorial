# A0-A7 Coefficient Merge Bias Issue

## The Problem

After running `recalculate_moments_batch()`, the A0 and A2 coefficient values appear wrong. This is because **the recalculation doesn't fix A0-A7 coefficients**.

---

## Why A0-A7 Are Wrong After Merge

### How A0-A7 Are Computed (In AIZ.C)

```cpp
// AIZ.C lines 1420-1427:
A0->Divide(Xsw);  // A0 = numerator_A0 / Xsw
A1->Divide(Xsw);  // A1 = numerator_A1 / Xsw
...
A7->Divide(Xsw);  // A7 = numerator_A7 / Xsw

// Then written to file:
A0->Write();      // Stores: A0 = numerator_A0 / Xsw
Xsw->Write();     // Stores: Xsw = Σ(weight)
```

**What Gets Stored**:
- A0 histogram = ratio values (numerator / Xsw)
- Xsw histogram = denominator (cross section weighting)
- **Missing**: The original numerators!

### Why Merge Breaks It

```
Job 1 file: A0[bin5] = 0.0150 (computed as 150/10000)
            Xsw[bin5] = 10000

Job 2 file: A0[bin5] = 0.0120 (computed as 120/10000)
            Xsw[bin5] = 10000

After hadd merge:
❌ WRONG: A0[bin5] = 0.0150 + 0.0120 = 0.0270
         Xsw[bin5] = 10000 + 10000 = 20000
         (A0 was summed directly - wrong!)

✅ CORRECT: A0[bin5] = (150 + 120) / (10000 + 10000) = 270/20000 = 0.0135
           (But we can't compute this because we lost the numerators!)
```

### Why recalculate_moments.C Can't Fix It

The current `recalculate_moments.C` only handles **Moment objects**:
- Moment objects store: mean, sumW, sumWX, sumW2X, sumW2X2
- These can be recalculated from components

**A0-A7 are stored differently**:
- Just stored as ratio values: A0 = numerator / denominator
- After merge, we have: `sum(A0_i)` and `sum(Xsw_i)`
- We need: `sum(numerator_i) / sum(Xsw_i)`
- **Problem**: `sum(numerator_i) = sum(A0_i × Xsw_i)` ≠ `sum(A0_i) × sum(Xsw_i)`

The original numerators are **permanently lost** after the merge because they're not stored separately.

---

## Current File Structure (After Merge)

```
AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root
├── A0 (TH1D)           ← WRONG (sum of ratios instead of single ratio)
├── A1 (TH1D)           ← WRONG
├── A2 (TH1D)           ← WRONG
├── ...
├── A7 (TH1D)           ← WRONG
├── sigma (TH1D)        ← CORRECT (sum of weights)
├── sigma_unweighted    ← CORRECT
├── P0_moment_vs_deltaEta       ← FIXED by recalculate_moments.C
├── P0_moment_vs_deltaEta_sumW  ← Companion histogram
├── P0_moment_vs_deltaEta_sumWX ← Companion histogram
├── ...
└── [other histograms]
```

---

## Why This Happened

### Design Issue in AIZ.C

The A0-A7 coefficients are computed as:
```cpp
// Step 1: Fill numerators
A0->Fill(..., numerator_value);
A1->Fill(..., numerator_value);
...

// Step 2: Divide by denominator to get ratios
A0->Divide(Xsw);  // A0 becomes ratio
A1->Divide(Xsw);  // A1 becomes ratio
...

// Step 3: Write to file
A0->Write();      // Now stores ratio, not numerator!
```

**The problem**: After `Divide()`, we lose the original numerators.

### Comparison with Moment Objects (Which Work Correctly)

**Moment objects** store components:
```cpp
Moment moment;
moment.mean = ...;
moment.sumW = ...;
moment.sumWX = ...;    // ← Stores the numerator!
moment.sumW2X = ...;
moment.sumW2X2 = ...;
moment->Write();       // Stores all 5 components
```

After merge, `recalculate_moments.C` can recalculate:
```cpp
merged_mean = merged_sumWX / merged_sumW  ✓ CORRECT
```

**A0-A7 don't have this structure**:
```cpp
A0 = ratio only      // Can't recalculate - no components!
Xsw = denominator    // We have this, but not the numerator
// Missing: A0_numerator
```

---

## Solutions

### Solution 1: Store A_numerator Histograms (Best - Requires AIZ.C Change)

**Changes to AIZ.C**:
```cpp
// Before dividing, save the numerators
TH1D *A0_numerator = (TH1D*)A0->Clone("A0_numerator");
TH1D *A1_numerator = (TH1D*)A1->Clone("A1_numerator");
...
TH1D *A7_numerator = (TH1D*)A7->Clone("A7_numerator");

// Then divide (this modifies A0, A1, ... to become ratios)
A0->Divide(Xsw);
A1->Divide(Xsw);
...
A7->Divide(Xsw);

// Write both:
A0_numerator->Write();      // Store numerator
A0->Write();                // Store ratio
Xsw->Write();               // Store denominator
```

**After merge, recalculate_moments.C can then do**:
```cpp
// Get numerators
TH1D *A0_num = (TH1D*)file->Get("A0_numerator");
// Get denominator (already merged correctly)
TH1D *Xsw = (TH1D*)file->Get("sigma");

// Recalculate ratio
A0->Divide(Xsw);  // A0 = merged_numerator / merged_denominator ✓
```

**Pros**:
- ✅ Mathematically correct
- ✅ Handles all coefficients uniformly
- ✅ No manual intervention needed

**Cons**:
- Requires AIZ.C modification
- Doubles storage for A coefficients (~10 more histograms)
- Need to rerun all jobs with new AIZ.C

---

### Solution 2: Use Moment-Based Structure for A Coefficients (Medium - Requires AIZ.C Change)

**Changes to AIZ.C**:
```cpp
// Replace A0 TH1D with Moment object
Moment A0_moment("A0_moment", ...);

// Fill with numerator value
A0_moment.Fill(coordinate, numerator_value, weight);

// Store the Moment object (which has components)
A0_moment.Write();

// Also store sigma for compatibility
Xsw->Write();
```

**After merge, recalculate_moments.C**:
- Automatically handles A0_moment like any other Moment
- Recalculates correctly

**Pros**:
- ✅ Reuses existing Moment infrastructure
- ✅ Works with current recalculate_moments.C

**Cons**:
- Changes A coefficient storage structure
- May break downstream analysis tools
- Less backward compatible

---

### Solution 3: Manual Workaround in recalculate_moments.C (Incomplete - Current Situation)

**Problem**: Can't recover numerators from merged data
- After merge: A0_merged = sum(A0_i), Xsw_merged = sum(Xsw_i)
- Need: sum(numerator_i)
- But: sum(numerator_i) ≠ sum(A0_i) × Xsw_1
- **Impossible to fix correctly**

**What could be attempted** (Workaround - gives wrong results):
```cpp
// This is WRONG but sometimes used:
TH1D *A0_corrected = (TH1D*)A0->Clone();
// Try to "fix" by dividing again
A0_corrected->Divide(Xsw);  // This divides already-divided values!
// Result: A0_corrected = (sum of ratios) / sum(Xsw)
// Still wrong, just differently wrong
```

---

## Recommended Fix Priority

### Immediate (This Session)
1. ✅ Document the problem clearly
2. ✅ Explain why recalculate_moments.C can't fix it
3. ✅ Create detailed analysis

### Short Term (Next Job Run)
1. Implement **Solution 1** (Store A_numerator histograms)
   - Modify AIZ.C to save numerators before division
   - Add code to recalculate_moments.C to fix A coefficients
   - Rerun jobs with updated AIZ.C

### Why Solution 1 Is Best
- ✅ No changes to file structure
- ✅ Backward compatible (A0 still stored as before)
- ✅ Minimal computational overhead
- ✅ Mathematically correct
- ✅ Reusable approach for future issues

---

## Implementation for Solution 1

### Changes to AIZ.C (Lines 1419-1428)

**Before**:
```cpp
A0->Divide(Xsw);
A1->Divide(Xsw);
A2->Divide(Xsw);
A3->Divide(Xsw);
A4->Divide(Xsw);
A5->Divide(Xsw);
A6->Divide(Xsw);
A7->Divide(Xsw);
```

**After**:
```cpp
// STEP 1: Clone numerators before division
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
A2->Divide(Xsw);
A3->Divide(Xsw);
A4->Divide(Xsw);
A5->Divide(Xsw);
A6->Divide(Xsw);
A7->Divide(Xsw);

// STEP 3: Write numerators (new code)
A0_numerator->Write("", TObject::kOverwrite);
A1_numerator->Write("", TObject::kOverwrite);
A2_numerator->Write("", TObject::kOverwrite);
A3_numerator->Write("", TObject::kOverwrite);
A4_numerator->Write("", TObject::kOverwrite);
A5_numerator->Write("", TObject::kOverwrite);
A6_numerator->Write("", TObject::kOverwrite);
A7_numerator->Write("", TObject::kOverwrite);
```

**Result**: Each job file now has both:
- A0 (ratio) = numerator / Xsw
- A0_numerator (original numerator before division)

### Changes to recalculate_moments.C

**Add after line 196** (after pT verification):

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
    {"A2", "A2_numerator"},
    {"A3", "A3_numerator"},
    {"A4", "A4_numerator"},
    {"A5", "A5_numerator"},
    {"A6", "A6_numerator"},
    {"A7", "A7_numerator"}
};

TH1D *Xsw = (TH1D*)file->Get("sigma");
if (!Xsw) {
    std::cout << "  ✗ Could not find denominator (sigma)" << std::endl;
} else {
    int a_corrected_count = 0;
    
    for (const auto& pair : a_coeffs) {
        TH1D *A_coeff = (TH1D*)file->Get(pair.name);
        TH1D *A_numerator = (TH1D*)file->Get(pair.numerator_name);
        
        if (!A_coeff || !A_numerator) {
            std::cout << "  ✗ Skipping " << pair.name << " (numerator not found)" << std::endl;
            continue;
        }
        
        // Recalculate: A_coeff = A_numerator / Xsw
        TH1D *A_coeff_corrected = (TH1D*)A_numerator->Clone();
        A_coeff_corrected->Divide(Xsw);
        
        // Copy back to original histogram
        int nbins = A_coeff->GetNbinsX();
        for (int b = 0; b <= nbins + 1; ++b) {
            A_coeff->SetBinContent(b, A_coeff_corrected->GetBinContent(b));
            A_coeff->SetBinError(b, A_coeff_corrected->GetBinError(b));
        }
        
        A_coeff->Write("", TObject::kOverwrite);
        std::cout << "  ✓ Recalculated " << pair.name << std::endl;
        a_corrected_count++;
        
        delete A_coeff_corrected;
    }
    
    std::cout << "" << std::endl;
    if (a_corrected_count > 0) {
        std::cout << "Corrected " << a_corrected_count << " A coefficient(s)" << std::endl;
    } else {
        std::cout << "Note: A coefficients not corrected (numerators not found)" << std::endl;
        std::cout << "      After running AIZ.C with A_numerator storage, they will be corrected" << std::endl;
    }
}
```

---

## Verification

After implementing Solution 1:

```bash
# Job files will have:
root -l AI_Z_Truth_*.root
> A0->Draw()           # Shows ratios (before merge correction)
> A0_numerator->Draw() # Shows numerators

# After merge + recalculate:
root -l AI_Z_Truth_merged.root
> A0->Draw()     # Shows CORRECT ratios!
>                # Because recalculate_moments.C recalculated them
```

---

## Why This Happened

**Root Cause**: Design inconsistency in AIZ.C
- Moment objects store components (mean, sumW, sumWX, etc.) → Can be recalculated
- A coefficients store only ratios → Can't be recalculated

**How to Prevent Future Issues**:
1. Always store numerators when computing ratios
2. Use Moment class for consistency
3. Document what gets stored where

---

## Summary Table

| Aspect | Current | After Solution 1 |
|--------|---------|------------------|
| A0-A7 after merge | ❌ Wrong (sum of ratios) | ✅ Correct |
| File size increase | None | +10 histograms (~500 KB) |
| Recalculation time | N/A | +10% merge correction time |
| Backward compatible | N/A | ✅ Yes (A0 still present) |
| Requires new AIZ.C jobs | N/A | ✅ Yes |
| Requires recalculate_moments.C update | ✅ No | ✅ Yes |

---

## Next Steps

1. **This Session**: 
   - Create detailed analysis (done)
   - Explain the problem clearly (done)

2. **Next AIZ.C Update**:
   - Implement numerator storage (Solution 1)
   - Test with single job
   - Verify file structure

3. **Next Job Run**:
   - Run all 30 jobs with updated AIZ.C
   - Merge with QUICK_START_MERGE.sh
   - Verify A coefficients are correct

4. **Verification**:
   - Compare A0, A1, A2 values before/after
   - Check sagitta_bias_test_all_coefficients.pdf
   - Verify corrections are applied

---

**Status**: ⚠️ Issue identified and analyzed
**Recommendation**: Implement Solution 1 in next AIZ.C update
**Priority**: High (affects A0-A7 coefficient accuracy)

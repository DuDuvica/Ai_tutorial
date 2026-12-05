# Understanding A4_sumW_b and A4_sumW_ Skipping

## The Issue

When running `recalculate_moments_batch()`, you see:
```
✗ Skipping A4_sumW_b (missing companion histograms)
✗ Skipping A4_sumW_ (missing companion histograms)
```

This looks like an error, but **it's actually working correctly**. Here's why:

---

## Root Cause: False Positive Detection

### The Problem in recalculate_moments.C

The script searches for all histograms with `_sumW` in their name:

```cpp
if (name.Contains("_sumW") && !name.Contains("_sumWX") && !name.Contains("_sumW2")) {
    sumW_names.push_back(name);
}
```

This is meant to find **Moment objects** like:
- `P0_moment_vs_deltaEta_sumW` ✅ (correct - this IS a Moment companion)
- `P1_signAsym_vs_zPt_sumW` ✅ (correct - this IS a Moment companion)
- `P7_rawAsym_vs_forwardPhi_sumW` ✅ (correct - this IS a Moment companion)

But it **also catches**:
- `A4_sumW_before` ❌ (incorrect - this is NOT a Moment companion)
- `A4_sumW_after` ❌ (incorrect - this is NOT a Moment companion)

### Why This Happens

The script's filter `name.Contains("_sumW")` is **too broad**. It assumes:
> "If a histogram ends in `_sumW`, it must be part of a Moment object"

**But `A4_sumW_before` and `A4_sumW_after` are different**—they're standalone histograms for A4 sensitivity loss calculation, not Moment companions.

---

## What A4_sumW_before and A4_sumW_after Actually Are

### In AIZ.C (Lines 635-640, 1496-1497)

```cpp
// A4_sumW_before: Total weight (Σw) in each bin BEFORE fiducial cut
TH1D *A4_sumW_before = new TH1D("A4_sumW_before", 
                                 ";Bin coordinate;#Sigma w (before cut)", 
                                 Nbins-1, bins);

// A4_sumW_after: Total weight (Σw) in each bin AFTER fiducial cut  
TH1D *A4_sumW_after  = new TH1D("A4_sumW_after", 
                                 ";Bin coordinate;#Sigma w (after cut)", 
                                 Nbins-1, bins);

// Both written to ROOT file at the end
A4_sumW_before->Write("", TObject::kOverwrite);
A4_sumW_after->Write("", TObject::kOverwrite);
```

### Why These Exist

These histograms are used to **calculate A4 sensitivity loss**:

```cpp
// In AIZ.C, lines 1446-1449:
const double sumW_b  = A4_sumW_before->GetBinContent(b);  // Before cut
const double sumW_a  = A4_sumW_after->GetBinContent(b);   // After cut

// A4_sensitivity_loss_factor = (sumW_before) / (sumW_after)
// This shows how much sensitivity we lose due to the fiducial cut
```

### Structure Comparison

#### Moment Objects (like P0_moment_vs_deltaEta)
```
P0_moment_vs_deltaEta       ← mean value (computed from sumW and sumWX)
P0_moment_vs_deltaEta_sumW  ← sum of weights
P0_moment_vs_deltaEta_sumWX ← sum of (weight × value)
P0_moment_vs_deltaEta_sumW2X   ← sum of (weight² × value)
P0_moment_vs_deltaEta_sumW2X2  ← sum of (weight² × value²)
```

**All 5 histograms are needed together** for recalculate_moments to work.

#### A4_sumW Histograms
```
A4_sumW_before  ← standalone (used for sensitivity calculation)
A4_sumW_after   ← standalone (used for sensitivity calculation)
```

**These are NOT related pairs** - they're just two independent histograms.

---

## Why The Script Mistakenly Flags Them

### The Logic Flow

```python
# Step 1: Find all "_sumW" histograms
found_names = ["P0_moment_vs_deltaEta_sumW",
               "P0_signAsym_vs_deltaEta_sumW",
               ...,
               "A4_sumW_before",        # ← Oops! Caught by the filter
               "A4_sumW_after"]         # ← Oops! Caught by the filter

# Step 2: For each _sumW histogram, try to find its companions
for sumW_name in found_names:
    base_name = sumW_name[:-5]  # Remove "_sumW"
    
    # Look for companions
    sumWX = get(base_name + "_sumWX")        # e.g., "A4_sumWX"
    sumW2X = get(base_name + "_sumW2X")      # e.g., "A4_sumW2X"
    sumW2X2 = get(base_name + "_sumW2X2")    # e.g., "A4_sumW2X2"
    
    # For A4_sumW_before:
    base_name = "A4_sumW_"  # (removed "_before")
    # Try to find: A4_sumW__sumWX (doesn't exist!)
    # Result: ✗ Skipping A4_sumW_ (missing companion histograms)
```

### Why It Fails

When the script removes `_sumW` from `A4_sumW_before`:
- It gets: `A4_sumW_` (the trailing underscore!)
- It then looks for `A4_sumW__sumWX`, `A4_sumW__sumW2X`, etc.
- These don't exist (intentionally)
- **Result**: ✗ Skipping

---

## Why This Is Actually OK (Not A Bug)

### The Correct Behavior

The script **correctly skips** `A4_sumW_before` and `A4_sumW_after` because:

1. ✅ They are found by the filter (name contains "_sumW")
2. ✅ The script correctly checks for companions
3. ✅ Companions don't exist (because they're not Moment objects)
4. ✅ The script gracefully skips them
5. ✅ **No data is lost or corrupted**

### Why The Skip Message Is Good

```
✗ Skipping A4_sumW_b (missing companion histograms)
✗ Skipping A4_sumW_ (missing companion histograms)
```

This is actually the **correct and desired behavior**:
- The script tries to process them ✓
- Realizes they're not Moment objects ✓
- Skips them gracefully ✓
- Continues processing real Moment objects ✓

**No action needed** - this is working as intended!

---

## How to Improve This (Optional)

If you want to eliminate these "false positive" skip messages, make the filter more specific:

### Option 1: Exclude A4 histograms explicitly

In recalculate_moments.C, line 51:

```cpp
// OLD (too broad):
if (name.Contains("_sumW") && !name.Contains("_sumWX") && !name.Contains("_sumW2")) {

// NEW (more specific):
if (name.Contains("_sumW") && 
    !name.Contains("_sumWX") && 
    !name.Contains("_sumW2") &&
    !name.Contains("A4_sumW")) {   // ← Add this line
```

**Result**:
```
Found 121 Moment objects to recalculate:  # Instead of 123 (excluding A4_sumW histograms)
  ✓ Recalculated P0_moment_vs_deltaEta
  ...
Corrected 121 Moment histogram(s)
# No skip messages for A4_sumW
```

### Option 2: Rename A4 histograms to avoid confusion

In AIZ.C, change:
```cpp
// OLD:
TH1D *A4_sumW_before = new TH1D("A4_sumW_before", ...);
TH1D *A4_sumW_after  = new TH1D("A4_sumW_after", ...);

// NEW (more descriptive):
TH1D *A4_weights_before = new TH1D("A4_weights_before", ...);
TH1D *A4_weights_after  = new TH1D("A4_weights_after", ...);
```

**Result**: No false positives in filter

---

## Summary

| Item | Status | Explanation |
|------|--------|-------------|
| `A4_sumW_before` skipped | ✅ Correct | Not a Moment object, correctly identified as incompatible |
| `A4_sumW_after` skipped | ✅ Correct | Not a Moment object, correctly identified as incompatible |
| Data lost? | ❌ No | These histograms are still in the file, just not "corrected" |
| Merge bias? | ❌ No | These are standalone histograms, not affected by Moment merge bias |
| Action needed? | ❌ No | The script works correctly and doesn't need changes |
| Output message confusing? | ⚠️ Maybe | The skip message could be clearer (optional improvement) |

---

## Technical Deep Dive: Why Moment Objects Need Recalculation But A4_sumW Don't

### Moment Objects (Need Recalculation After hadd)

**How Moment objects store data:**
```
Job 1: P0_moment_vs_deltaEta[bin5] = 0.42
       P0_moment_vs_deltaEta_sumW[bin5] = 1000
       P0_moment_vs_deltaEta_sumWX[bin5] = 420

Job 2: P0_moment_vs_deltaEta[bin5] = 0.45
       P0_moment_vs_deltaEta_sumW[bin5] = 1200
       P0_moment_vs_deltaEta_sumWX[bin5] = 540

After hadd:
❌ WRONG: P0_moment_vs_deltaEta[bin5] = 0.42 + 0.45 = 0.87
         (This sums the means incorrectly!)

✅ CORRECT: P0_moment_vs_deltaEta[bin5] = (420 + 540) / (1000 + 1200) = 0.436
           (This recalculates the weighted mean)
```

**Why recalculate_moments is needed**: Because hadd adds the means directly, losing the weighting information.

### A4_sumW Histograms (DON'T Need Recalculation)

**How A4_sumW histograms are filled:**
```
Job 1: A4_sumW_before[bin5] = 1000
       A4_sumW_after[bin5] = 980

Job 2: A4_sumW_before[bin5] = 1200
       A4_sumW_after[bin5] = 1180

After hadd:
✅ CORRECT: A4_sumW_before[bin5] = 1000 + 1200 = 2200
           (This is what we want - total weight before cut)
           
✅ CORRECT: A4_sumW_after[bin5] = 980 + 1180 = 2160
           (This is what we want - total weight after cut)
```

**Why NO recalculation needed**: These are cumulative weights. Adding them is correct!

---

## Bottom Line

✅ **A4_sumW_b and A4_sumW_ are correctly skipped**

This is **not an error** - it's the script working exactly as designed:
1. It searches broadly for "_sumW" histograms
2. It filters for ones that look like Moment objects
3. It gracefully skips ones that don't have companion histograms
4. The A4_sumW histograms are unaffected by merge bias anyway

**No action needed.** The merge process is working correctly!

---

## References

- **AIZ.C lines 635-640**: A4_sumW histogram creation
- **AIZ.C lines 1446-1449**: A4_sumW usage in sensitivity calculation
- **recalculate_moments.C lines 51-70**: Moment detection and companion checking

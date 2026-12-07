# Complete Merge Workflow with Bias Correction

## Overview

After running parallel Condor jobs, you have:
1. 30+ job output files (one per job)
2. Need to merge them into final analysis files
3. Must correct the bias in Moment histograms

## Step-by-Step Workflow

### Step 1: Run Merge Script
```bash
./merge_aiz_results.sh
```

**Output:** 3 merged files:
- `AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root`
- `AI_Z_Truth_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root`
- `AI_Z_Truth_realisticSagitta_0.100_Zai_finalbinningPowheg_pT_NormXsec.root`

### Step 2: Correct Biased Moment Histograms
```bash
root -l -b -q -e '.L recalculate_moments.C' -e 'recalculate_moments_batch();'
```

**What This Does:**
- Recalculates ~380 Moment-based histograms (across all files)
- Fixes bias introduced by `hadd`
- Preserves all count histograms (already correct)
- Updates merged files in-place

### Step 3: Verify Correction
```bash
root -l -b -q -e '
TFile f("AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root");
TH1D *h = (TH1D*)f.Get("P2_moment_vs_deltaEta");
cout << "P2 mean (corrected): " << h->GetMean() << endl;
'
```

---

## Understanding the Bias

### Why Bias Occurs

AIZ.C stores Moment objects with 5 linked histograms:
```
sumW     (sum of weights)        ✓ Summed correctly by hadd
sumWX    (sum of weight×value)   ✓ Summed correctly by hadd
mean     (calculated = sumWX/sumW) ✗ ADDED INCORRECTLY by hadd
```

When `hadd` merges 30 files:
- Correct: `mean = (sum of all sumWX) / (sum of all sumW)`
- Wrong: `mean = sum of all individual means` ← This is 30× too large!

### Impact Examples

| Histogram | Before Merge | 30 Files Merged (Wrong) | After Correction |
|-----------|---|---|---|
| P2_moment_vs_deltaEta bin1 | 0.0048 | 0.144 | 0.0048 ✓ |
| Mean pT | 30 GeV | 1100 GeV | 30 GeV ✓ |
| P4_signAsym | 0.005 | 0.15 | 0.005 ✓ |

The bias factor is approximately equal to the number of files merged!

---

## Which Histograms Are Affected?

### ✓ Already Correct (No Action Needed)
- Count histograms: P0, P1, ..., P7
- Kinematic histograms: pT, eta, Y, acoplanarity, etc.
- Raw histograms: 2D angular distributions

### ✗ Biased (Fixed by recalculate_moments.C)
- **Moment histograms**: `{Pn}_moment_vs_*` (angular moments)
- **Sign asymmetries**: `{Pn}_signAsym_vs_*` (charge asymmetries)
- **Lever arms**: `{Pn}_squared_vs_*` (lever arm factors)
- **Raw asymmetries**: `{Pn}_rawAsym_vs_*`

~40-50 per configuration type (380 total across all 3 merged files)

---

## Common Issues

### Q: Do I always need to run recalculate_moments.C?
**A:** YES! Whenever you use `hadd` to merge files containing AIZ.C output, you must run this correction.

### Q: Can I merge already-merged files?
**A:** Yes, but you must correct after each merge operation.

### Q: What if I forgot to correct the files?
**A:** Simply run:
```bash
root -l -b -q -e '.L recalculate_moments.C' -e 'recalculate_moments_batch();'
```
It will fix the biased histograms (can be run on already-corrected files too - it will recalculate correctly).

### Q: How do I know if correction worked?
**A:** Compare mean values before and after:
```bash
# Before correction
root -l -b -q test_comparison.C   # results look wrong (1100 GeV pT)

# After correction  
root -l -b -q test_comparison.C   # results look correct (~30 GeV pT)
```

---

## Implementation Details

### Moment Object Structure
```cpp
struct Moment {
    TH1D *mean;      // Final result: mean = sumWX / sumW
    TH1D *sumW;      // Sum of weights
    TH1D *sumWX;     // Sum of weight × value
    TH1D *sumW2X;    // Sum of weight² × value
    TH1D *sumW2X2;   // Sum of weight² × value²
};
```

The macro uses sumW, sumWX, sumW2X, sumW2X2 to recalculate mean and error correctly.

### Error Propagation
```
variance = (sumW2X2 - 2*mu*sumW2X + mu²*w²) / w²
error = √variance
```

Where `mu = sumWX / sumW` is the corrected mean.

---

## See Also
- [MERGE_BIAS_FIX_EXPLAINED.md](MERGE_BIAS_FIX_EXPLAINED.md) - Detailed technical explanation
- [recalculate_moments.C](recalculate_moments.C) - The correction macro
- [merge_aiz_results.sh](merge_aiz_results.sh) - The merge script


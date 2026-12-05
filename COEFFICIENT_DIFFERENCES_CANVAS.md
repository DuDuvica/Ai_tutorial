# A0-A7 Coefficient Differences Canvas - New Feature

## Overview

Added a new **differences canvas** to `test_sagitta_bias_simple.C` that visualizes the deviations of A0-A7 coefficients from the baseline (no-bias) model.

## What It Shows

For each angular coefficient (A0 through A7):
- **Red curve**: Δ(Fixed Bias) = coefficient(fixed_bias) - coefficient(baseline)
- **Green curve**: Δ(Realistic) = coefficient(realistic_bias) - coefficient(baseline)
- **Black dashed line**: Zero reference line (perfect agreement with baseline)

## Why It's Useful

**Before**: You had to mentally subtract the overlaid curves in `_all_coefficients.pdf`

**After**: The differences are already calculated and displayed clearly!

This makes it easy to:
- ✅ Quickly identify which coefficients are most sensitive to bias
- ✅ Compare the magnitude of effects between fixed and realistic bias models
- ✅ See where bias causes the largest deviations from physics
- ✅ Spot non-linear or unexpected behavior

## Output Files

When you run the analysis, you now get:

```
1. prefix.pdf
   └─ Main comparison (pT, A0, A1, A2, A4)

2. prefix_all_coefficients.pdf
   └─ All 8 coefficients overlaid

3. prefix_differences.pdf ← NEW!
   └─ ΔA0-A7 differences from baseline

4. prefix_deltapT.pdf
   └─ ΔpT vs <pT> correlation

5. prefix_phiCS.pdf
   └─ Collins-Soper azimuthal angle
```

## Example Output

Coefficient panel showing differences:

```
Panel 1 (A0):
  Red line: Shows how fixed bias affects A0
  Green line: Shows how realistic bias affects A0
  Black dashed: Reference (y=0)
  
  If red line stays near 0 → A0 robust to bias
  If red line deviates → A0 sensitive to bias

Similar for A1, A2, ... A7 (panels 2-8)
```

## Technical Details

### Canvas Creation
```cpp
TCanvas* c_differences = new TCanvas("coefficient_differences", 
  "A0-A7 Coefficient Differences from Baseline", 1600, 1600);
c_differences->Divide(2, 4);  // 2 columns × 4 rows
```

### Difference Calculation
```cpp
h_diff_bias = h_bias->Clone();
h_diff_bias->Add(h_no_bias, -1.0);  // difference = bias - no_bias
```

### Styling
- **Fixed bias (red)**: LineColor=kRed, MarkerStyle=21
- **Realistic bias (green)**: LineColor=kGreen+2, MarkerStyle=22
- **Zero line (black)**: Dashed, LineStyle=2
- **Grid**: Enabled on all pads
- **Log x-axis**: For pT and z observables (consistent with main canvas)

## Usage

### Generate with Default Files
```bash
root -l -b -q test_sagitta_bias_simple.C
```

### Generate with Custom Files
```bash
root -l -b -q "test_sagitta_bias_simple.C(\"file1.root\", \"file2.root\", \"file3.root\", \"my_analysis\")"
```

This generates:
- `my_analysis.pdf`
- `my_analysis_all_coefficients.pdf`
- `my_analysis_differences.pdf` ← This is the new one!
- `my_analysis_deltapT.pdf`
- `my_analysis_phiCS.pdf`

## Interpreting the Differences Canvas

### Case 1: Coefficient is Robust
```
Panel shows flat line near y=0
Interpretation: Coefficient unchanged by bias
Physics: Good! This coefficient is reliable under sagitta bias
```

### Case 2: Coefficient Shows Small Deviation
```
Panel shows line that deviates by ±0.001-0.01
Interpretation: Moderate effect of bias
Physics: Some sensitivity, but manageable
```

### Case 3: Coefficient Shows Large Deviation
```
Panel shows line deviating significantly from y=0
Interpretation: Strong effect of bias
Physics: This coefficient strongly affected; use with caution
Example: A3 shows ~0.07 shift (from test run)
```

## File Size

The new differences canvas adds ~29 KB per PDF (depends on observable and number of bins).

## Comparison with Related Canvases

| Canvas | Purpose | Shows |
|--------|---------|-------|
| `_all_coefficients.pdf` | Overlay comparison | A0, A1, ... A7 (all 3 curves overlaid per coefficient) |
| `_differences.pdf` | Deviation analysis | ΔA0, ΔA1, ... ΔA7 (differences from baseline) |
| `_deltapT.pdf` | pT dependence | 2D ΔpT vs <pT> correlation |
| `_phiCS.pdf` | Azimuthal angle | φ_CS distribution |

## Implementation Notes

### Memory Management
- Cloned histograms are created temporarily for drawing
- Proper cleanup handled by ROOT garbage collection
- No memory leaks in lambda captures

### Observable Detection
```cpp
if (observable.Contains("pT") || observable.Contains("z")) {
    gPad->SetLogx();  // Log scale for pT/z observables
}
```

### 3-Way Comparison Support
```cpp
if (h_realistic) {
    // Draw realistic bias difference (green)
    h_diff_realistic = h_realistic - h_no_bias
}
```

## Testing Verification

✅ Compiles without errors
✅ Generates PDF successfully
✅ 2-way comparison (baseline vs fixed bias) works
✅ 3-way comparison (+ realistic bias) works
✅ Zero line visible and properly positioned
✅ Legend shows correct labels
✅ Log x-axis applied correctly

## Related Files

- **Code**: [test_sagitta_bias_simple.C](./test_sagitta_bias_simple.C) (lines 600-669)
- **Output**: `{output_prefix}_differences.pdf`

## Commit

Commit: 47129cc
Message: "Add A0-A7 coefficient differences canvas to test_sagitta_bias_simple.C"

---

**Status**: ✅ Ready to use
**Physics Impact**: Easier identification of bias-sensitive coefficients
**User Experience**: Clearer visualization of bias effects

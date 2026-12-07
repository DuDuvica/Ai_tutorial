# Using test_sagitta_bias_simple.C

A ROOT macro to compare sagitta bias effects between analysis output files. The macro can perform 2-way or 3-way comparisons and generates PDFs comparing ΔpT, A3, mean pT(e⁺), mean pT(e⁻), A0, and A4 coefficients.

## Quick Start

### Default usage (2-way comparison: no-bias vs fixed bias)
```bash
root -l -b -q test_sagitta_bias_simple.C
```

This runs with built-in default filenames:
- File 1 (baseline): `AI_Z_Truth_Fiducial_testPowheg_pT_NormXsec.root`
- File 2 (with fixed bias): `AI_Z_Truth_Fiducial_sagittaBias_testPowheg_pT_NormXsec.root`

**Output:** `sagitta_bias_test.pdf`, `sagitta_bias_test_phiCS.pdf`

---

## Three-Way Comparison (New Feature)

Compare baseline vs fixed bias (±0.4%) vs realistic bias:

```bash
root -l -b -q 'test_sagitta_bias_simple.C("file_no_bias.root","file_fixed_bias.root","file_realistic_bias.root",true)'
```

### Function signature
```cpp
void test_sagitta_bias_simple(
    TString file_no_bias = "AI_Z_Truth_Fiducial_testPowheg_pT_NormXsec.root",
    TString file_with_bias = "AI_Z_Truth_Fiducial_sagittaBias_testPowheg_pT_NormXsec.root",
    TString file_realistic = "AI_Z_Truth_Fiducial_realisticSagitta_testPowheg_pT_NormXsec.root",
    Bool_t compare_three_ways = false
)
```

**Arguments:**
- **Argument 1** = baseline file (no bias applied) - Blue
- **Argument 2** = file with fixed ±0.4% sagitta bias applied - Red
- **Argument 3** = file with realistic sagitta bias applied - Green
- **Argument 4** = set to `true` to enable 3-way comparison

---

## Two-Way Comparison

### Custom Files
```bash
root -l -b -q 'test_sagitta_bias_simple.C("your_baseline.root","your_biased.root")'
```

### Using Y-binned files
```bash
root -l -b -q 'test_sagitta_bias_simple.C("AI_Z_Truth_Fiducial_testPowheg_Y_NormXsec.root","AI_Z_Truth_Fiducial_sagittaBias_testPowheg_Y_NormXsec.root")'
```

---

## Interactive Mode

### Load and run with defaults (2-way)
```bash
root -l
.L test_sagitta_bias_simple.C
test_sagitta_bias_simple()
```

### Load and run 3-way comparison
```bash
root -l
.L test_sagitta_bias_simple.C
test_sagitta_bias_simple("no_bias.root", "fixed_bias.root", "realistic_bias.root", true)
```

---

## Output

The macro generates:
1. **sagitta_bias_test.pdf** - Multi-panel comparison (6 panels for 2-way, all 3 datasets visible in 3-way)
2. **sagitta_bias_test_phiCS.pdf** - Collins-Soper frame φ_CS analysis (4 panels)
3. **Console output** - Statistical analysis and interpretation

### PDF Contents

#### sagitta_bias_test.pdf (6 panels):
| Panel | Comparison | 2-way | 3-way |
|-------|-----------|-------|-------|
| 1 | ΔpT vs η | Baseline (Blue) vs Fixed Bias (Red) | + Realistic (Green) |
| 2 | A3 coefficient | Baseline (Blue) vs Fixed Bias (Red) | + Realistic (Green) |
| 3 | Mean pT(e⁺) vs η | Baseline (Blue) vs Fixed Bias (Red) | + Realistic (Green) + Zoom |
| 4 | Mean pT(e⁻) vs η | Baseline (Blue) vs Fixed Bias (Red) | + Realistic (Green) + Zoom |
| 5 | A0 coefficient | Baseline (Blue) vs Fixed Bias (Red) | + Realistic (Green) |
| 6 | A4 coefficient | Baseline (Blue) vs Fixed Bias (Red) | + Realistic (Green) |

#### sagitta_bias_test_phiCS.pdf (4 panels):
| Panel | Analysis | Description |
|-------|----------|-------------|
| 1 | Distribution Overlay | Raw φ_CS histograms |
| 2 | Ratio Comparison | Bias/Baseline and (if 3-way) Realistic/Baseline ratios |
| 3 | Normalized Overlay | Probability distributions overlaid |
| 4 | Statistics Summary | Mean, RMS, χ² test results for all datasets |

### Color Legend
- **Blue**: Baseline / No bias
- **Red**: Fixed sagitta bias (±0.4%)
- **Green**: Realistic sagitta bias
- **Magenta**: Ratio plot in φ_CS panel

### Console Output Example
```
======================================================================
SAGITTA BIAS TEST RESULTS
======================================================================

Without sagitta bias (baseline):
  ΔpT mean: 0.355 GeV
  ΔpT RMS:  2.123 GeV
  A3 mean:  208.9
  A3 RMS:   456.2
  pT+ mean: 42.5 GeV
  pT- mean: 42.5 GeV

With +0.4%/-0.4% sagitta bias:
  ΔpT mean: -0.122 GeV
  ΔpT RMS:  2.145 GeV
  A3 mean:  -26.9
  A3 RMS:   431.7
  pT+ mean: 42.7 GeV
  pT- mean: 42.3 GeV

Effect of sagitta bias:
  ΔpT shift:        -0.477 GeV
  A3 shift:         -235.8
  A3 sensitivity:   493.9 /GeV
  Relative A3 shift: -112.9%
```

---

## Sagitta Bias Details

### Fixed Sagitta Bias (Simple Test)
Applied in [AIZ.C](AIZ.C) with `applySagittaBias = true`:
- **e⁺ pT:** × 1.004 (+0.4% bias)
- **e⁻ pT:** × 0.996 (-0.4% bias)

This simulates a uniform, charge-dependent momentum scale difference.

### Realistic Sagitta Bias (From ATLAS Data)
Applied in [AIZ.C](AIZ.C) with `applyRealisticSagittaBias = true`:
- **Formula:** p_T^reco = p_T^true / (1 + q × δ_s × p_T^true)
- **Charge-dependent:** Positive and negative leptons have opposite-sign shifts
- **pT-dependent:** Effect increases linearly with transverse momentum
- **Representative value:** δ_s ~ 0.0004 TeV⁻¹ (or 0.4 TeV⁻¹)

This more accurately represents the ATLAS muon sagitta bias from Run-2 calibration.

---

## Examples

### Compare default pT-binned files (2-way)
```bash
cd /data/dust/user/ludovica/CraigMacro/Tutorial_AI/Ai_tutorial
root -l -b -q test_sagitta_bias_simple.C
# Output: sagitta_bias_test.pdf, sagitta_bias_test_phiCS.pdf
```

### Compare Y-binned files (2-way)
```bash
cd /data/dust/user/ludovica/CraigMacro/Tutorial_AI/Ai_tutorial
root -l -b -q 'test_sagitta_bias_simple.C("AI_Z_Truth_Fiducial_testPowheg_Y_NormXsec.root","AI_Z_Truth_Fiducial_sagittaBias_testPowheg_Y_NormXsec.root")'
# Output: sagitta_bias_test.pdf, sagitta_bias_test_phiCS.pdf (with Y-binned results)
```

### Three-way comparison (pT-binned)
```bash
cd /data/dust/user/ludovica/CraigMacro/Tutorial_AI/Ai_tutorial
root -l -b -q 'test_sagitta_bias_simple.C("AI_Z_Truth_Fiducial_testPowheg_pT_NormXsec.root","AI_Z_Truth_Fiducial_sagittaBias_testPowheg_pT_NormXsec.root","AI_Z_Truth_Fiducial_realisticSagitta_testPowheg_pT_NormXsec.root",true)'
# Output: sagitta_bias_test.pdf (3-way), sagitta_bias_test_phiCS.pdf (3-way)
```

### Three-way comparison (Y-binned)
```bash
root -l -b -q 'test_sagitta_bias_simple.C("AI_Z_Truth_Fiducial_testPowheg_Y_NormXsec.root","AI_Z_Truth_Fiducial_sagittaBias_testPowheg_Y_NormXsec.root","AI_Z_Truth_Fiducial_realisticSagitta_testPowheg_Y_NormXsec.root",true)'
```

### Run from Python
```python
import ROOT
ROOT.gROOT.ProcessLine(".L test_sagitta_bias_simple.C")
# 2-way comparison
ROOT.gROOT.ProcessLine('test_sagitta_bias_simple("file1.root", "file2.root")')
# 3-way comparison
ROOT.gROOT.ProcessLine('test_sagitta_bias_simple("file1.root", "file2.root", "file3.root", true)')
```

---

## Interpretation Guide

### A3 Sensitivity Classification
- **SENSITIVE** (shift > 5%): A3 measurement is affected by sagitta bias → corrections needed
- **ROBUST** (shift ≤ 5%): A3 measurement is stable against sagitta bias → safe to use

### Key Metrics
- **A3 shift**: Absolute change in A3 value
- **A3 sensitivity**: Rate of A3 change per GeV of ΔpT change
- **Relative A3 shift**: Percentage change compared to baseline

### 3-Way Comparison Insights
- **Fixed vs Realistic**: Compare uniform bias (simple model) vs pT-dependent bias (realistic ATLAS data)
- **Which is closer to data?**: Usually realistic bias better matches observed detector effects
- **Sensitivity difference**: Varies between fixed and realistic bias → indicates pT-dependence of effects

---

## Troubleshooting

### File not found error
```
Error in <TFile::Open>: (TFile::Open) file does not exist
```
**Solution:** Ensure files are in the current directory or provide full paths:
```bash
root -l -b -q 'test_sagitta_bias_simple.C("/path/to/file1.root","/path/to/file2.root")'
```

### 3-way comparison not working
```
WARNING: Could not open realistic bias file, reverting to 2-way comparison
```
**Solution:** 
1. Ensure all three files exist
2. Set the 4th argument to `true`:
```bash
root -l -b -q 'test_sagitta_bias_simple.C("file1.root","file2.root","file3.root",true)'
```

### Histogram not found error
```
Histogram not found: pT_diff_vs_eta
```
**Solution:** Files must be generated by [AIZ.C](AIZ.C) with the appropriate analysis flags. Check that histogram names match the analysis mode (pT-binned vs Y-binned).

### Empty plots in PDF
**Solution:** Verify that the input ROOT files contain the required histograms and have non-zero entries.

### φ_CS plot is empty
**Solution:** Check that the "phi" histogram was saved to the ROOT file. This histogram is generated by `getCSFAngles()` in [TLVUtils.cxx](TLVUtils.cxx).

---

## Related Files
- [AIZ.C](AIZ.C) - Main analysis macro (generates input files)
  - Set `applySagittaBias = true` for fixed bias
  - Set `applyRealisticSagittaBias = true` for realistic bias
  - **Never set both to true simultaneously** (protection in place)
- [run_sagitta_test.sh](run_sagitta_test.sh) - Batch script to generate baseline and bias files
- [TLVUtils.cxx](TLVUtils.cxx) - Utility functions including `getCSFAngles()` for φ_CS calculation
- [sagitta_bias_test.pdf](sagitta_bias_test.pdf) - Example 2-way output
- [sagitta_bias_test_phiCS.pdf](sagitta_bias_test_phiCS.pdf) - Example φ_CS output

---

## Notes
- The macro is designed to work on ROOT files produced by [AIZ.C](AIZ.C)
- All input files must have been analyzed with compatible settings (same fiducial cuts, normalization, etc.)
- The comparison assumes files represent different bias scenarios (baseline, fixed bias, realistic bias)
- For 3-way comparison, all three files should ideally use the same event sample with different bias treatments
- Output histograms include zoomed insets for pT plots to show small differences clearly
- The "phi" histogram in outputs is actually φ_CS (Collins-Soper frame), not lab-frame phi


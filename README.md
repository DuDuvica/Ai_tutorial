# Ai_tutorial — Z Angular Coefficient Analysis

Quick utilities for computing and analyzing angular coefficients (A0-A7) from Z boson decays using ROOT and TLVUtils.

---

## Quick Start (3 steps)

```bash
# 1. Activate environment and navigate
conda activate MAC
cd /data/dust/user/ludovica/CraigMacro/Tutorial_AI/Ai_tutorial

# 2. Run AIZ.C with pT binning
root -l -b -q "AIZ(false)"    # pT binning

# 3. Run AIZ.C with |Y| binning
root -l -b -q "AIZ(true)"     # Rapidity binning
```

---

## Core Workflow

### 1. Single File Analysis
```bash
root -l -b -q "AIZ(false)"                    # Compute A0-A7 vs pT
root -l -b -q "AIZ(true)"                     # Compute A0-A7 vs |Y|
root -l -b -q "AIZ(false, 4)"                 # With polynomial P4 diagnostics
```

**Output files:**
- `AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root` (pT binning)
- `AI_Z_Truth_Zai_finalbinningPowheg_Y_NormXsec.root` (Y binning)
- `AI_A0_comparison.pdf`, `AI_A1_comparison.pdf`, ... (coefficient distributions)

### 2. Merge Multiple Job Files
```bash
# After Condor jobs complete:
hadd AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root \
     AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec_job*.root
```

### 3. Recalculate Merged Coefficients
```bash
# CRITICAL: Fixes A0-A7 normalization after merge
root -l -b -q "recalculate_moments(\"AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root\")"
```

See **MERGE_WORKFLOW.md** for details.

---

## Configuration Options

### Essential Flags

| Flag | Type | Purpose |
|------|------|---------|
| `isY` | bool | `false` = pT binning; `true` = |Y| binning |
| `test` | bool | Quick run on first N events (faster for testing) |
| `normXS` | bool | Normalize by cross-section (recommended: `true`) |
| `ifTrueOnly` | bool | Use only truth-level leptons (recommended: `true`) |

### Sagitta Bias Flags

| Flag | Purpose | Example |
|------|---------|---------|
| `applySagittaBias` | Fixed 0.4% momentum bias | `applySagittaBias=true` |
| `applyRealisticSagittaBias` | pT-dependent ATLAS-like bias | `applyRealisticSagittaBias=true` |
| `sagittaBias_TeVinv` | Bias strength [TeV⁻¹] | `sagittaBias_TeVinv=0.1` |

**Note:** Only one bias can be enabled at a time.

See **REALISTIC_SAGITTA_BIAS.md** for details.

### Fiducial Cuts

| Flag | Purpose |
|------|---------|
| `FiducialCut` | Enable fiducial cuts (default: `true`) |
| `FiducialCutEtaonly` | Only |η| < 2.5 cut (no pT) |
| `FiducialCutCCCF` | Central-Central or Central-Forward cut |
| `FiducialCutCFonly` | Central-Forward only |
| `FiducialCutCCAsym` | Asymmetric CC cut |
| `FiducialCutCCconf` | CC with pT confidence threshold |

### Polynomial Diagnostics

```bash
# Run with polynomial P4 diagnostics
root -l -b -q "AIZ(false, 4)"     # polynomial_index = 4

# Available indices: 0-7 (corresponding to P0-P7)
# Multiple runs append: set appendPolynomialOutputs=false to overwrite
```

Outputs `P4_polynomial.pdf`, `P4_sensitivity.pdf`, and stores `P4_moment_vs_*` histograms.

---

## Key Documentation

### Merge & Normalization
- **MERGE_WORKFLOW.md** — Complete merge workflow with recalculate_moments
- **A_COEFFICIENT_MERGE_BIAS_ANALYSIS.md** — Why merging breaks A0-A7 and how to fix

### Sagitta Bias
- **SAGITTA_BIAS_COMPLETE_GUIDE.md** — Comprehensive sagitta bias reference
- **REALISTIC_SAGITTA_BIAS.md** — pT-dependent ATLAS-like bias implementation
- **REALISTIC_SAGITTA_QUICK_START.md** — Quick reference for realistic bias
- **TEST_SAGITTA_BIAS_USAGE.md** — Testing framework for bias validation

### Dataset & Condor
- **ZEE_DATASET_GUIDE.md** — Z→ee dataset configuration
- **ZEE_ANALYSIS_README.md** — Z boson analysis setup
- **DATASET_PROCESSING_GUIDE.md** — Full data processing workflow
- **CONDOR_README.md** — HPC job submission and management

### Analysis
- **SAGITTA_BIAS_FLAG_PROTECTION.md** — Ensuring bias flags don't interfere

---

## Common Tasks

### Process a Single Dataset File
```bash
root -l -b -q "AIZ(false)"    # Process with defaults
```

### Batch Process Multiple Jobs on Condor
```bash
# Submit to Condor (see CONDOR_README.md)
./submit_zee_aiz_condor.py --njobs 100 --isY false

# After jobs complete, merge results
hadd AI_Z_*.root AI_Z_*_job*.root

# Recalculate merged coefficients
root -l -b -q "recalculate_moments(\"AI_Z_*.root\")"
```

### Test Sagitta Bias Effect
```bash
root -l -b -q "AIZ(false, -1, \"\", -1, -1, -1, false, true)"
# Runs with applySagittaBias=true for validation
```

See **TEST_SAGITTA_BIAS_USAGE.md**.

### Display Coefficient Comparison
```bash
root -l -b -q "display_AI(\"file1.root\", \"file2.root\")"
```

Creates `AI_A0_comparison.pdf`, `AI_A1_comparison.pdf`, etc.

---

## Important Notes

### Merge Bias Fix
⚠️ **After merging files with `hadd`, ALWAYS run `recalculate_moments()`**

Without this step:
- A0-A7 coefficients are summed incorrectly (~4x their true value)
- Moment-based histograms (P0-P7) are also wrong

This is because `hadd` sums ratios instead of recalculating them from components.

### A4 Sensitivity Loss
The plotted A4 factor is:
```
SensitivityLossFactor = σ(A4)_after / σ(A4)_before
                      = √[(N_eff_before × <P4²>_before) / (N_eff_after × <P4²>_after)]
```

Values: `< 1` = improved precision, `= 1` = unchanged, `> 1` = worsened precision

Zoom plot with: `zoomA4SensitivityLoss=true` to see bulk distribution (y-axis capped at 20).

### Mutual Exclusivity of Bias Flags
Only ONE of these can be true at once:
- `applySagittaBias` (fixed 0.4% bias)
- `applyRealisticSagittaBias` (pT-dependent bias)

Enabling both will error out.

---

## Files

| File | Purpose |
|------|---------|
| `AIZ.C` | Main coefficient computation macro |
| `TLVUtils.cxx` | Angular coefficient polynomials (P0-P7) |
| `recalculate_moments.C` | Fixes merge bias (CRITICAL after hadd) |
| `display_AI.C` | Display and compare coefficients from multiple files |
| `submit_zee_aiz_condor.py` | Condor job submission script |
| `merge_aiz_results.sh` | Merge and recalculate workflow automation |

---

## Example: Complete Workflow

```bash
# 1. Test run locally
root -l -b -q "AIZ(false)"

# 2. Submit 100 jobs to Condor
./submit_zee_aiz_condor.py --njobs 100 --isY false

# 3. Wait for jobs to complete
# (monitor with condor_q)

# 4. Merge all job outputs
hadd AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root \
     AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec_job*.root

# 5. Recalculate coefficients (FIX MERGE BIAS!)
root -l -b -q "recalculate_moments(\"AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root\")"

# 6. Display results
root -l -b -q "display_AI(\"AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root\")"

# 7. Inspect plots
open AI_A0_comparison.pdf AI_A1_comparison.pdf ...
```

---

## Troubleshooting

| Problem | Solution |
|---------|----------|
| A0-A7 show values ~4 instead of ~1 | Run `recalculate_moments()` on merged file |
| "Bias flags enabled" error | Only enable ONE of `applySagittaBias` / `applyRealisticSagittaBias` |
| File not found error | Check path and filename spelling |
| Merge bias in merged file | Missing `recalculate_moments()` step |
| Polynomial outputs not appearing | Ensure `appendPolynomialOutputs=true` (default) |

---

## References

- **TLVUtils**: Angular coefficient polynomial basis (P0-P7)
- **AIZ.C**: Main analysis macro, integrates TLVUtils polynomials
- **recalculate_moments.C**: Post-processing to fix merge bias
- **Condor scripts**: Batch submission infrastructure

For detailed workflow, see **MERGE_WORKFLOW.md**.

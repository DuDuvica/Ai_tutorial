# Complete Sagitta Bias Guide

## Overview

Two mutually-exclusive sagitta bias implementations are available in [AIZ.C](AIZ.C), with automatic protection preventing misconfiguration.

---

## Quick Reference

| Feature | Fixed Bias | Realistic Bias |
|---------|-----------|----------------|
| **Flag** | `applySagittaBias` | `applyRealisticSagittaBias` |
| **Formula** | Constant ±0.4% | p_T-dependent ATLAS-like |
| **Charge Dependence** | e+: +0.4%, e-: -0.4% | e+: negative, e-: positive |
| **pT Scale** | Independent | Linear with pT |
| **Use Case** | Fixed systematic test | Realistic detector behavior |
| **Recommended** | No | Yes (default for physics) |

---

## Configuration

### Flag Locations in AIZ.C

**Lines 28-30:**
```cpp
bool applySagittaBias = false;              // Enable fixed bias
bool applyRealisticSagittaBias = false;     // Enable realistic pT-dependent bias
double sagittaBias_TeVinv = 0.1;            // Bias value [TeV^-1] when realistic is enabled
```

### Protection

**Lines 32-39:**
- Global startup check
- Prevents both flags = true simultaneously
- Exits immediately with clear error

**Lines 227-232 (inside AIZ function):**
- Function-level redundant check
- Displays configuration status
- Early return with error message

---

## How to Use

### 1. Run with No Bias (Baseline)

```cpp
bool applySagittaBias = false;
bool applyRealisticSagittaBias = false;
```

```bash
root -l -b -q 'AIZ.C'
```

**Output:** No sagitta bias applied.

---

### 2. Run with Fixed 0.4% Bias

```cpp
bool applySagittaBias = true;               // Enable
bool applyRealisticSagittaBias = false;     // Disable
```

```bash
root -l -b -q 'AIZ.C'
```

**Configuration output:**
```
 applySagittaBias (fixed 0.4%): 1
 applyRealisticSagittaBias (pT-dependent): 0
```

**Applied bias:**
- e+ (charge +1): pT × 1.004  (+0.4%)
- e- (charge -1): pT × 0.996  (-0.4%)

**Use case:** Testing how fixed systematic bias affects A_i measurements.

---

### 3. Run with Realistic pT-Dependent Bias (RECOMMENDED)

```cpp
bool applySagittaBias = false;              // Disable
bool applyRealisticSagittaBias = true;      // Enable
double sagittaBias_TeVinv = 0.1;            // Set bias value
```

```bash
root -l -b -q 'AIZ.C'
```

**Configuration output:**
```
 applySagittaBias (fixed 0.4%): 0
 applyRealisticSagittaBias (pT-dependent): 1 [δ_s = 0.1 TeV^-1]
```

**Applied formula:**
$$p_{\mathrm{T}}^{\mathrm{reco}} = \frac{p_{\mathrm{T}}^{\mathrm{true}}}{1 + q \cdot \delta_s \cdot p_{\mathrm{T}}^{\mathrm{true}}}$$

**Example effects at δ_s = 0.1 TeV^-1:**

| pT | e+ Bias | e- Bias | Net Effect |
|----|---------|---------|-----------|
| 40 GeV | -0.4% | +0.4% | Opposite signs |
| 50 GeV | -0.5% | +0.5% | Growing asymmetry |
| 100 GeV | -1.0% | +1.0% | Linear scaling |

**Use case:** Most realistic for ATLAS detector studies.

---

### 4. Available Bias Values

Choose from common ATLAS values:

```cpp
// Typical residual ID bias
sagittaBias_TeVinv = 0.1;

// Conservative mean ± statistical uncertainty
sagittaBias_TeVinv = 0.018;    // Mean
sagittaBias_TeVinv = -0.012;   // Lower (mean - 1σ)
sagittaBias_TeVinv = 0.048;    // Upper (mean + 1σ)

// Extreme: maximum local bias before correction
sagittaBias_TeVinv = 0.4;
```

---

### 5. INVALID: Both Flags Enabled

```cpp
bool applySagittaBias = true;
bool applyRealisticSagittaBias = true;      // ERROR!
```

```bash
root -l -b -q 'AIZ.C'
```

**Output (immediate exit):**
```
*** ERROR at startup: Both applySagittaBias and applyRealisticSagittaBias are enabled!
*** Please disable one of them. These are mutually exclusive:
***   - applySagittaBias (fixed 0.4% bias)
***   - applyRealisticSagittaBias (pT-dependent ATLAS-like bias)

[Process terminates with exit code 1]
```

---

## Generate Comparison Plots

After running AIZ.C with different bias configurations:

```bash
# With realistic bias enabled:
root -l -b -q 'AIZ.C'
# Output: AI_Z_Truth_Fiducial_sagittaBias_testPowheg_pT_NormXsec.root

# Compare against baseline (no bias):
# (Edit AIZ.C, disable realistic bias, run again)
root -l -b -q 'AIZ.C'
# Output: AI_Z_Truth_Fiducial_testPowheg_pT_NormXsec.root

# Generate comparison plots:
root -l -b -q test_sagitta_bias_simple.C

# Outputs:
#   - sagitta_bias_test.pdf (6-panel: ΔpT, A3, pT±, A0, A4)
#   - sagitta_bias_test_phiCS.pdf (4-panel: φ_CS distributions)
```

---

## Expected Observations

### With Realistic Bias (δ_s = 0.1 TeV^-1)

**ΔpT Distribution:**
- Shows linear pT dependence
- Clear charge asymmetry
- e+ peaks below zero, e- above zero
- Asymmetry increases with pT

**pT(e+) vs η & pT(e-) vs η:**
- Diverging mean values at high pT
- Realistic charge-dependent distortion
- Structure depends on bias value

**A_3 Coefficient:**
- Sensitivity may change due to pT-dependent charge asymmetry
- Effect grows with higher pT leptons

**A_4 Coefficient:**
- Significantly modified by charge-dependent pT shift
- Shows clear CP asymmetry signature
- Bias makes visible underlying detector effects

**φ_CS Distribution:**
- Unchanged (angular distribution independent of pT scale)
- Useful control distribution

---

## Documentation Files

### Quick Start
📖 [REALISTIC_SAGITTA_QUICK_START.md](REALISTIC_SAGITTA_QUICK_START.md)
- Get running in 5 minutes
- Common bias values
- Expected observations

### Flag Protection Details
📖 [SAGITTA_BIAS_FLAG_PROTECTION.md](SAGITTA_BIAS_FLAG_PROTECTION.md)
- How protection works
- Both-layers explained
- Testing procedures

### Physics Implementation
📖 [REALISTIC_SAGITTA_IMPLEMENTATION_SUMMARY.md](REALISTIC_SAGITTA_IMPLEMENTATION_SUMMARY.md)
- Formula derivation
- Physics background
- ATLAS references

### Original Documentation
📖 [TEST_SAGITTA_BIAS_USAGE.md](TEST_SAGITTA_BIAS_USAGE.md)
- How to run comparison macro
- Interpreting plots

📖 [REALISTIC_SAGITTA_BIAS.md](REALISTIC_SAGITTA_BIAS.md)
- Detailed physics explanation
- Charge dependence details

---

## Common Workflows

### Workflow 1: Physics Study (Recommended)

```bash
cd /data/dust/user/ludovica/CraigMacro/Tutorial_AI/Ai_tutorial

# 1. Generate baseline (no bias)
# Edit AIZ.C: set both flags = false
root -l -b -q 'AIZ.C'

# 2. Generate with realistic bias
# Edit AIZ.C: set applyRealisticSagittaBias = true, sagittaBias_TeVinv = 0.1
root -l -b -q 'AIZ.C'

# 3. Create comparison plots
root -l -b -q test_sagitta_bias_simple.C

# 4. Analyze results in sagitta_bias_test.pdf
```

### Workflow 2: Systematic Uncertainty Study

```bash
# Study how A_i sensitivity changes with different bias values

for BIAS in 0.1 0.4 0.018; do
  # Edit AIZ.C: set sagittaBias_TeVinv = $BIAS
  # Run AIZ.C
  # Analyze output
done
```

### Workflow 3: Fixed Bias Comparison

```bash
# Compare old fixed bias approach with new realistic approach

# Generate with fixed bias
# Edit AIZ.C: applySagittaBias = true, applyRealisticSagittaBias = false
root -l -b -q 'AIZ.C'

# Generate with realistic bias
# Edit AIZ.C: applySagittaBias = false, applyRealisticSagittaBias = true
root -l -b -q 'AIZ.C'

# Compare A_i changes
```

---

## Troubleshooting

### "Both flags enabled" Error

**Symptom:**
```
*** ERROR at startup: Both applySagittaBias and applyRealisticSagittaBias are enabled!
```

**Fix:**
1. Edit [AIZ.C](AIZ.C) lines 28-29
2. Set exactly ONE to `true`:
   ```cpp
   bool applySagittaBias = false;
   bool applyRealisticSagittaBias = true;  // Choose ONE
   ```
3. Save and re-run

---

### Results Identical to Baseline

**Symptom:** No difference between biased and no-bias runs

**Cause:** Both flags still false

**Fix:**
```cpp
bool applyRealisticSagittaBias = true;      // Enable realistic bias
double sagittaBias_TeVinv = 0.1;            // Ensure value is set
```

---

### Cannot See Charge Asymmetry

**Symptom:** No visible difference in e+ vs e- distributions

**Cause:** Bias value too small or pT range too narrow

**Solution:**
1. Increase bias value: `sagittaBias_TeVinv = 0.4`
2. Look at higher pT bins (60-100 GeV) where effect is larger
3. Check both e+ and e- side-by-side in comparison plots

---

## Implementation Details

### Code Locations

| Feature | File | Lines |
|---------|------|-------|
| Flag definitions | [AIZ.C](AIZ.C) | 28-30 |
| Startup protection | [AIZ.C](AIZ.C) | 32-39 |
| Fixed bias | [AIZ.C](AIZ.C) | 740-746 |
| Realistic bias | [AIZ.C](AIZ.C) | 748-759 |
| Config output | [AIZ.C](AIZ.C) | 219-232 |
| Function-level check | [AIZ.C](AIZ.C) | 227-232 |

### Physics References

**ATLAS Run-2 Muon Momentum Calibration**

Typical ID bias before alignment | 0.1 TeV^-1
ID bias distribution mean | 0.018 TeV^-1
ID bias distribution RMS | 0.085 TeV^-1
Maximum CB bias (before correction) | 0.4 TeV^-1
Residual CB bias (after correction) | 0.0002 TeV^-1
Uncertainty on correction | 0.03 TeV^-1

---

## Summary

✅ **Two bias modes:** Fixed (testing) and Realistic (physics)  
✅ **Automatic protection:** Cannot enable both simultaneously  
✅ **Clear configuration:** Always see which bias is active  
✅ **Comprehensive docs:** Quick start, details, troubleshooting  

**Ready to explore sagitta bias effects!** 🚀

---

**Questions or issues?** Check the relevant documentation file above or examine [AIZ.C](AIZ.C) lines 28-39 for the protection mechanism.

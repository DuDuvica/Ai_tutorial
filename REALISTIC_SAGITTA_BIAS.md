# Realistic pT-Dependent Sagitta Bias Implementation

## Overview

Implemented realistic ATLAS Run-2 style sagitta bias in [AIZ.C](AIZ.C), replacing the simple fixed-percentage bias with a physically accurate pT-dependent model.

**Status**: ✅ Ready to use  
**Date**: 2026-12-03

---

## Physics Background

### Sagitta Bias Definition

The sagitta bias is a charge-dependent distortion of the reconstructed momentum caused by detector effects (primarily inner detector track curvature measurement errors):

$$p_T^{\mathrm{reco}} = \frac{p_T^{\mathrm{true}}}{1 + q \cdot \delta_s \cdot p_T^{\mathrm{true}}}$$

Where:
- **q** = charge of lepton (±1 for electron/positron)
- **δ_s** = sagitta bias parameter [TeV⁻¹]
- **p_T^true** = true transverse momentum [GeV] (converted to TeV in formula)

### First-Order Approximation

$$\frac{\Delta p_T}{p_T} \simeq -q \cdot \delta_s \cdot p_T$$

**Key insight**: The fractional momentum error **increases linearly with pT**!
- For 50 GeV electron with δ_s = 0.1 TeV⁻¹: ~0.5% effect
- For 100 GeV electron: ~1.0% effect
- For 150 GeV electron: ~1.5% effect

### Opposite Effect for Opposite Charges

- **Positron (q=+1)**: p_T becomes **smaller** (negative bias)
- **Electron (q=-1)**: p_T becomes **larger** (positive bias)

This creates a **charge asymmetry** in the reconstructed distribution.

---

## ATLAS Run-2 Reference Values

From ATLAS muon momentum calibration (applicable to electrons with similar detector geometry):

| Quantity | Value [TeV⁻¹] | Context |
|----------|-------|---------|
| **Typical ID bias** | ~0.1 | Before correction |
| Mean bias (2016–2018) | 0.018 | Distribution center |
| RMS (2016–2018) | 0.085 | Variation |
| **Maximum local bias** | 0.4 | Worst case |
| **Residual after correction** | 0.0002 | After in situ |
| Uncertainty on correction | ~0.03 | Systematic error |

---

## Implementation in AIZ.C

### Configuration Flags

```cpp
bool applySagittaBias = false;              // Simple fixed bias (original)
bool applyRealisticSagittaBias = false;     // pT-dependent realistic bias (NEW)
double sagittaBias_TeVinv = 0.1;            // δ_s [TeV⁻¹] - set to desired value
```

### Application Code

```cpp
// Realistic pT-dependent sagitta bias (ATLAS-like)
if (applyRealisticSagittaBias) {
  double pt_plus_TeV = ep.Pt() / 1000.0;    // Convert to TeV
  double pt_minus_TeV = em.Pt() / 1000.0;
  
  // Apply pT-dependent sagitta bias with opposite sign for each charge
  double pt_plus_biased = ep.Pt() / (1.0 + 1.0 * sagittaBias_TeVinv * pt_plus_TeV);
  double pt_minus_biased = em.Pt() / (1.0 - 1.0 * sagittaBias_TeVinv * pt_minus_TeV);
  
  ep.SetPtEtaPhiM(pt_plus_biased, ep.Eta(), ep.Phi(), 0);
  em.SetPtEtaPhiM(pt_minus_biased, em.Eta(), em.Phi(), 0);
}
```

---

## Usage Examples

### Example 1: Typical ID bias (δ_s = 0.1 TeV⁻¹)

```cpp
applyRealisticSagittaBias = true;
sagittaBias_TeVinv = 0.1;
```

**Expected effects** (50 GeV electrons):
- Positron: p_T reduced by ~0.5%
- Electron: p_T increased by ~0.5%
- ΔpT effect: ~1% difference between charges

### Example 2: Mean bias (δ_s = 0.018 TeV⁻¹)

```cpp
applyRealisticSagittaBias = true;
sagittaBias_TeVinv = 0.018;
```

**Expected effects** (50 GeV electrons):
- Positron: p_T reduced by ~0.09%
- Electron: p_T increased by ~0.09%
- Smaller but realistic effect

### Example 3: Maximum local bias (δ_s = 0.4 TeV⁻¹)

```cpp
applyRealisticSagittaBias = true;
sagittaBias_TeVinv = 0.4;
```

**Expected effects** (50 GeV electrons):
- Positron: p_T reduced by ~2.0%
- Electron: p_T increased by ~2.0%
- Worst-case scenario

### Example 4: Systematic uncertainty study

```cpp
// Run three scenarios:
sagittaBias_TeVinv = 0.018 - 0.03;  // Lower bound: -0.012
sagittaBias_TeVinv = 0.018;          // Central: 0.018
sagittaBias_TeVinv = 0.018 + 0.03;  // Upper bound: 0.048
```

---

## Comparison: Fixed vs. Realistic Bias

### Fixed Bias (old `applySagittaBias`)

```
Positron: p_T × 1.004 = +0.4% (constant for all pT)
Electron: p_T × 0.996 = -0.4% (constant for all pT)
```

**Problem**: Same fractional effect at all pT - not realistic

### Realistic Bias (new `applyRealisticSagittaBias`)

```
Positron: p_T / (1 + δ_s × p_T_TeV)
Electron: p_T / (1 - δ_s × p_T_TeV)
```

**Advantage**: Effect scales with pT - matches detector physics

---

## Expected Impact on A_i Measurements

The realistic sagitta bias will have **pT-dependent effects**:

1. **Moderate pT region (40-60 GeV)**:
   - Similar to fixed 0.4% bias
   - A3 may show 5-10% sensitivity (like before)

2. **High pT region (>80 GeV)**:
   - Larger effects (1-2% fractional change)
   - A3 may show 10-20% sensitivity

3. **Low pT region (<40 GeV)**:
   - Smaller effects (<0.3% fractional change)
   - A3 less affected

The **overall effect depends on the pT spectrum** of your Z events.

---

## Integration with Comparison Macro

The [test_sagitta_bias_simple.C](test_sagitta_bias_simple.C) macro can be used to compare:

```bash
# Generate files with realistic bias:
root -l -b -q 'AIZ.C'  # with applyRealisticSagittaBias = true

# Then compare:
root -l -b -q 'test_sagitta_bias_simple.C("file_nobias.root","file_realistic_bias.root")'
```

Output PDFs will show:
- ΔpT vs η (now pT-dependent)
- A3 sensitivity (expected to vary with pT)
- Mean pT(e±) charge asymmetry
- phiCS distributions (should be unaffected)

---

## Implementation Details

### Coordinate Conversion

Since σ_s is in [TeV⁻¹] and pT is in [GeV]:

$$\text{Formula in GeV: } p_T^{\mathrm{reco}} = \frac{p_T^{\mathrm{true}}}{1 + q \cdot \delta_s \cdot \frac{p_T^{\mathrm{true}}}{1000}}$$

Code:
```cpp
double pt_plus_TeV = ep.Pt() / 1000.0;  // Convert GeV → TeV
double pt_plus_biased = ep.Pt() / (1.0 + sagittaBias_TeVinv * pt_plus_TeV);
```

### Sign Convention

| Particle | Charge | Formula | Effect |
|----------|--------|---------|--------|
| Positron | q=+1 | 1 + δ_s × p_T | Denominator increases → p_T decreases |
| Electron | q=-1 | 1 - δ_s × p_T | Denominator decreases → p_T increases |

---

## Files Modified

- [AIZ.C](AIZ.C)
  - Added flag: `applyRealisticSagittaBias`
  - Added parameter: `sagittaBias_TeVinv`
  - Implemented realistic bias formula
  - Kept old simple bias for reference

---

## Validation

To validate the implementation:

1. **Check dimensions**: 
   - δ_s in [TeV⁻¹], p_T in [GeV] → product is dimensionless ✓

2. **Check sign**:
   - Positron (q=+1): denominator > 1 → p_T decreases ✓
   - Electron (q=-1): denominator < 1 → p_T increases ✓

3. **Check magnitude** (δ_s = 0.1 TeV⁻¹, p_T = 50 GeV):
   - Fractional effect = 0.1 × 0.05 = 0.005 = 0.5% ✓

4. **Check limits**:
   - δ_s = 0: No bias applied ✓
   - Small δ_s: Linear approximation valid ✓

---

## References

**ATLAS Run-2 Muon Calibration**:
- Inner Detector alignment: `ATLAS muon momentum calibration in Run-2`
- Combined muon: `ATLAS electron and photon performance (Run-2)`
- Sagitta bias: characteristic of track curvature measurement in solenoidal field

**Physics Formula**:
- Collins-Soper frame: Used for A_i extraction
- Charge asymmetry: Expected from sagitta bias
- Kinematic distribution: pT-weighted effects

---

## Future Work

Possible enhancements:

1. **pT-dependent parameter**: `sagittaBias_TeVinv(pT)` function
2. **Gaussian uncertainty**: Random δ_s drawn from N(0.018, 0.085)
3. **Gaussian envelope with tail**: Mix of biases from different detector regions
4. **Comparison plots**: Show ΔpT vs pT to visualize linear dependence
5. **Efficiency plots**: Verify no bias in kinematic acceptance

---

## Quick Reference

| Scenario | Flag | δ_s [TeV⁻¹] | Use Case |
|----------|------|-----------|----------|
| No bias | false | — | Baseline |
| Simple fixed | true | — | Old comparison |
| Realistic (typical) | true | 0.1 | Standard test |
| Realistic (mean) | true | 0.018 | Conservative |
| Realistic (max) | true | 0.4 | Worst case |
| Systematic study | true | varied | Uncertainty band |

---

**Status**: ✅ Ready for production use  
**Last updated**: 2026-12-03

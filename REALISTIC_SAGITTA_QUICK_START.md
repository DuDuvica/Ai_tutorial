# Quick Start: Realistic Sagitta Bias

## Enable the Feature

In [AIZ.C](AIZ.C), modify the flags:

```cpp
// Around line 28-30:
bool applyRealisticSagittaBias = true;      // Enable realistic pT-dependent bias
double sagittaBias_TeVinv = 0.1;            // Set bias value [TeV^-1]
```

## Common Values

### Typical ID Bias (Recommended for first tests)
```cpp
sagittaBias_TeVinv = 0.1;  // ~0.1 TeV^-1
```
**Effect at 50 GeV**: ±0.5% opposite signs for e+/e-

### Realistic Mean ± Uncertainty
```cpp
sagittaBias_TeVinv = 0.018;  // Central value (conservative)
// Or sweep:
sagittaBias_TeVinv = -0.012;  // Lower (0.018 - 0.03)
sagittaBias_TeVinv = 0.048;   // Upper (0.018 + 0.03)
```

### Maximum Local Bias (Worst case)
```cpp
sagittaBias_TeVinv = 0.4;   // Maximum observed
```
**Effect at 50 GeV**: ±2.0% opposite signs for e+/e-

## Generate Test Files

```bash
cd /data/dust/user/ludovica/CraigMacro/Tutorial_AI/Ai_tutorial

# Edit AIZ.C with desired δ_s value, then run:
root -l -b -q 'AIZ.C'

# Output files:
# - AI_Z_Truth_Fiducial_testPowheg_pT_NormXsec.root (baseline)
# - AI_Z_Truth_Fiducial_sagittaBias_testPowheg_pT_NormXsec.root (with realistic bias)
```

## Compare Results

```bash
# Generate comparison plots:
root -l -b -q test_sagitta_bias_simple.C

# Or specify custom files:
root -l -b -q 'test_sagitta_bias_simple.C("file_nobias.root","file_realistic.root")'

# Outputs:
# - sagitta_bias_test.pdf (6-panel: ΔpT, A3, pT±, A0, A4)
# - sagitta_bias_test_phiCS.pdf (4-panel: φ_CS distributions)
```

## Expected Observations

### Key Differences from Fixed Bias

| Feature | Fixed 0.4% | Realistic δ_s=0.1 |
|---------|-----------|-------------------|
| **At 40 GeV** | -0.4% all | -0.4% |
| **At 50 GeV** | -0.4% all | -0.5% |
| **At 60 GeV** | -0.4% all | -0.6% |
| **At 100 GeV** | -0.4% all | -1.0% |
| **Pattern** | Constant | Linear with pT |
| **Physical** | Artificial | Realistic |

### Impact on Analysis

1. **ΔpT distribution**: 
   - Now shows pT-dependent structure
   - Charge asymmetry increases with pT

2. **A3 coefficient**:
   - Sensitivity may vary by pT bin
   - Overall effect larger than fixed bias (at high pT)

3. **Mean pT(e±)**:
   - Now diverges significantly at high pT
   - Shows clear pT-dependent charge asymmetry

4. **φ_CS distribution**:
   - Unaffected (angular distribution independent of pT scale)

## Interpretation

The realistic bias makes visible:
- **Linear pT dependence** of sagitta effects
- **Charge asymmetry** varying with momentum
- **Physics-based** detector effects, not artificial calibration

This is **much closer to real ATLAS data** than the fixed percentage bias.

## Troubleshooting

### "File has no keys" error
Check that you ran AIZ.C with the new flags properly:
```cpp
applyRealisticSagittaBias = true;
sagittaBias_TeVinv = 0.1;
```

### Results look identical to fixed bias
Might happen if:
1. You didn't recompile/reload AIZ.C
2. `applyRealisticSagittaBias` is still false
3. Both flags are true (they don't interfere)

## File Locations

- Main code: [AIZ.C](AIZ.C) lines 28-30 (flags), 740-759 (implementation)
- Documentation: [REALISTIC_SAGITTA_BIAS.md](REALISTIC_SAGITTA_BIAS.md)
- Comparison tool: [test_sagitta_bias_simple.C](test_sagitta_bias_simple.C)
- Usage guide: [TEST_SAGITTA_BIAS_USAGE.md](TEST_SAGITTA_BIAS_USAGE.md)

---

**Ready to explore realistic sagitta bias effects on A_i measurements!** 🚀

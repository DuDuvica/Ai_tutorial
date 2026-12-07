# Sagitta Bias Flag Protection

## ✅ Protection Added

A mutual exclusivity protection has been added to [AIZ.C](AIZ.C) to prevent both `applySagittaBias` and `applyRealisticSagittaBias` from being enabled at the same time.

---

## How It Works

### Protection Locations

**1. Global Startup Check** (Lines 32-39 in [AIZ.C](AIZ.C))

```cpp
// Protection: ensure both sagitta bias types cannot be enabled simultaneously
if (applySagittaBias && applyRealisticSagittaBias) {
  cerr << "\n*** ERROR at startup: Both applySagittaBias and applyRealisticSagittaBias are enabled!" << endl;
  cerr << "*** Please disable one of them. These are mutually exclusive:" << endl;
  cerr << "***   - applySagittaBias (fixed 0.4% bias)" << endl;
  cerr << "***   - applyRealisticSagittaBias (pT-dependent ATLAS-like bias)" << endl;
  exit(1);
}
```

This runs when AIZ.C is loaded and immediately exits if both flags are true.

**2. Function-Level Check** (Lines 227-232 in [AIZ.C](AIZ.C))

Inside the `AIZ()` function, the configuration output includes:

```cpp
cout << " applySagittaBias (fixed 0.4%): " << applySagittaBias << endl;
cout << " applyRealisticSagittaBias (pT-dependent): " << applyRealisticSagittaBias;
if (applyRealisticSagittaBias) cout << " [δ_s = " << sagittaBias_TeVinv << " TeV^-1]";
cout << endl;

// Check mutual exclusivity of sagitta bias flags
if (applySagittaBias && applyRealisticSagittaBias) {
  cout << "\n*** ERROR: Both applySagittaBias and applyRealisticSagittaBias are enabled!" << endl;
  cout << "*** These are mutually exclusive:" << endl;
  cout << "***   - applySagittaBias (fixed 0.4% bias)" << endl;
  cout << "***   - applyRealisticSagittaBias (pT-dependent ATLAS-like bias)" << endl;
  cout << "*** Please disable one of them and re-run." << endl;
  return;
}
```

This provides a clear error message even if the first check is bypassed.

---

## Valid Flag Combinations

| `applySagittaBias` | `applyRealisticSagittaBias` | Status | Bias Applied |
|-------------------|---------------------------|--------|--------------|
| `false` | `false` | ✅ Valid | None (baseline) |
| `true` | `false` | ✅ Valid | Fixed 0.4% opposite signs |
| `false` | `true` | ✅ Valid | pT-dependent realistic (ATLAS-like) |
| `true` | `true` | ❌ **ERROR** | Macro exits |

---

## Usage

### Enable Fixed Bias (0.4%)

```cpp
bool applySagittaBias = true;              // Enable fixed bias
bool applyRealisticSagittaBias = false;    // Keep disabled
```

**Output when macro runs:**
```
 applySagittaBias (fixed 0.4%): 1
 applyRealisticSagittaBias (pT-dependent): 0
```

### Enable Realistic Bias (pT-dependent)

```cpp
bool applySagittaBias = false;              // Keep disabled
bool applyRealisticSagittaBias = true;      // Enable realistic bias
double sagittaBias_TeVinv = 0.1;            // Set bias value
```

**Output when macro runs:**
```
 applySagittaBias (fixed 0.4%): 0
 applyRealisticSagittaBias (pT-dependent): 1 [δ_s = 0.1 TeV^-1]
```

### INVALID: Both Enabled

```cpp
bool applySagittaBias = true;               // Enable fixed bias
bool applyRealisticSagittaBias = true;      // Enable realistic bias
```

**Output when macro runs:**
```
*** ERROR at startup: Both applySagittaBias and applyRealisticSagittaBias are enabled!
*** Please disable one of them. These are mutually exclusive:
***   - applySagittaBias (fixed 0.4% bias)
***   - applyRealisticSagittaBias (pT-dependent ATLAS-like bias)
```

Macro terminates immediately with `exit(1)`.

---

## Why This Matters

The two bias implementations are **physically incompatible**:

1. **Fixed Bias** (`applySagittaBias = true`)
   - Applies constant -0.4% to e+ and +0.4% to e-
   - Independent of pT
   - Useful for testing fixed systematic effects

2. **Realistic Bias** (`applyRealisticSagittaBias = true`)
   - Applies pT-dependent bias using formula: p_T^reco = p_T^true / (1 + q·δ_s·p_T)
   - Scales linearly with pT
   - Charge-dependent opposite signs
   - Realistic for ATLAS detector behavior

**Applying both simultaneously would:**
- Double-apply the bias (physically incorrect)
- Create confusing and non-physical results
- Make it impossible to interpret A_i measurements
- Waste computing resources on a meaningless scenario

The protection prevents this mistake automatically.

---

## Implementation Details

### Why Global Check?
The global protection (at lines 32-39) catches the error **immediately** when AIZ.C is loaded, before any processing starts. This fails fast and clearly.

### Why Function-Level Check?
The function-level protection (inside `AIZ()`) provides a second safety net. Even if someone modifies the flags after loading but before calling `AIZ()`, the check catches it with a clear error message.

### Protection Strength
✅ **Two-layer protection** ensures the error is caught with crystal-clear messages at the earliest opportunity.

---

## Testing

To verify the protection works:

```bash
cd /data/dust/user/ludovica/CraigMacro/Tutorial_AI/Ai_tutorial

# Test 1: Valid - realistic bias only
root -l -b -q 'AIZ.C'  # Both false (baseline)

# Test 2: Enable realistic bias
# Edit AIZ.C: set applyRealisticSagittaBias = true
root -l -b -q 'AIZ.C'  # Works ✓

# Test 3: Enable fixed bias instead
# Edit AIZ.C: set applyRealisticSagittaBias = false; applySagittaBias = true
root -l -b -q 'AIZ.C'  # Works ✓

# Test 4: Try to enable both
# Edit AIZ.C: set both = true
root -l -b -q 'AIZ.C'  # ERROR ✗ (as expected)
```

---

## Configuration Best Practices

**Always check before running:**

```cpp
// In AIZ.C, verify exactly ONE of these is true:
bool applySagittaBias = false;              // Set to true OR
bool applyRealisticSagittaBias = false;     // Set to true (but not both!)
```

**Recommended default:**
```cpp
bool applySagittaBias = false;              // Off: use if specifically testing fixed bias
bool applyRealisticSagittaBias = false;     // Off: use realistic bias for physics studies
```

**For realistic bias studies:**
```cpp
bool applySagittaBias = false;              // Off
bool applyRealisticSagittaBias = true;      // On
double sagittaBias_TeVinv = 0.1;            // Choose value: 0.1, 0.018, 0.4, etc.
```

---

## References

- **Fixed Bias Implementation**: [AIZ.C](AIZ.C) lines 740-746
- **Realistic Bias Implementation**: [AIZ.C](AIZ.C) lines 748-759
- **Protection Check (startup)**: [AIZ.C](AIZ.C) lines 32-39
- **Protection Check (function)**: [AIZ.C](AIZ.C) lines 227-232
- **Physics Background**: [REALISTIC_SAGITTA_BIAS.md](REALISTIC_SAGITTA_BIAS.md)

---

## Summary

✅ **Protection Status:** Active  
✅ **Error Messages:** Clear and actionable  
✅ **Safety Level:** Two-layer (startup + function)  
✅ **Performance Impact:** None (checks only at startup and function entry)  

The macro is now protected against accidental misconfiguration!

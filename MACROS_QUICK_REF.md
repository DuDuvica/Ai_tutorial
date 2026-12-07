# Macros & Scripts Quick Reference

## 🎯 Most Important (Use These First)

### 1. AIZ.C — Compute Coefficients
```bash
root -l -b -q "AIZ(false)"                    # pT binning
root -l -b -q "AIZ(true)"                     # Y binning
root -l -b -q -e "test=true;" -e "AIZ(false)" # Quick test
```

### 2. recalculate_moments.C — Fix Merge Bias ⚠️ CRITICAL
```bash
# ALWAYS run after merging!
root -l -b -q "recalculate_moments(\"merged.root\")"
```

### 3. display_AI.C — View & Compare
```bash
root -l -b -q "display_AI(\"file.root\")"
root -l -b -q "display_AI(\"file1.root\", \"file2.root\")"
```

---

## 🔧 Batch Processing

### Submit Jobs
```bash
python submit_zee_aiz_condor.py --njobs 100 --isY false
```

### Monitor
```bash
condor_q
watch condor_q  # continuous
```

### Merge & Fix
```bash
./merge_aiz_results.sh
# OR manually:
hadd merged.root *.root
root -l -b -q "recalculate_moments(\"merged.root\")"
```

---

## 🧪 Testing

### Quick Single-File Test
```bash
root -l -b -q -e "test=true;" -e "AIZ(false)"
```

### Compare Bias Effects
```bash
root -l -b -q "test_sagitta_bias_simple(\"file1.root\", \"file2.root\", \"file3.root\")"
```

### Run All Polynomials
```bash
./run_all_polynomials.sh
```

---

## 📋 File Purposes Summary

| File | Purpose | Use When |
|------|---------|----------|
| **AIZ.C** | Main analysis | Computing coefficients |
| **recalculate_moments.C** | Fix merge bias | After `hadd` merge |
| **display_AI.C** | View/compare | Inspecting results |
| **test_sagitta_bias_simple.C** | Compare bias scenarios | Testing bias effects |
| **submit_zee_aiz_condor.py** | Batch submission | Large datasets |
| **merge_aiz_results.sh** | Smart merge | Combining job outputs |
| **run_all_polynomials.sh** | Multiple runs | Testing all polynomials |
| **run_aiz_zee_condor.sh** | Full workflow | Complete Condor pipeline |

---

## ⚡ Quick Workflows

### Local Analysis (Single File)
```bash
root -l -b -q "AIZ(false)"
root -l -b -q "display_AI(\"AI_Z_*.root\")"
```

### Batch Processing (Condor)
```bash
python submit_zee_aiz_condor.py --njobs 100
# wait for jobs...
./merge_aiz_results.sh
root -l -b -q "display_AI(\"AI_Z_*.root\")"
```

### Test Sagitta Bias
```bash
root -l -b -q "AIZ(false)"                                       # No bias
root -l -b -q -e "applySagittaBias=true;" -e "AIZ(false)"       # Fixed bias
root -l -b -q -e "applyRealisticSagittaBias=true;" -e "AIZ(false)" # Realistic
root -l -b -q "test_sagitta_bias_simple(\"file1.root\", \"file2.root\", \"file3.root\")"
```

---

## 🚨 Common Mistakes & Fixes

| Mistake | Symptom | Fix |
|---------|---------|-----|
| Forgot recalculate_moments | A0-A7 ~4× too large | Run: `root -l -b -q "recalculate_moments(\"file.root\")"` |
| Both bias flags enabled | ERROR: Bias flags enabled | Disable one of: `applySagittaBias` or `applyRealisticSagittaBias` |
| Wrong binning | Wrong x-axis | Use `AIZ(false)` for pT, `AIZ(true)` for Y |
| File not found | Cannot open file | Check path, use `pwd` and `ls` to verify |
| Jobs stuck | condor_q shows pending | Check logs: `cat condor_logs/*.err` |

---

## 📖 Full Documentation

For complete details, see: **MACROS_AND_SCRIPTS_TUTORIAL.md**

---

## 🔗 Key Links

- **README.md** — Start here
- **GETTING_STARTED.md** — Step-by-step workflows
- **MERGE_WORKFLOW.md** — Merge process details
- **CONDOR_README.md** — HPC details
- **SAGITTA_BIAS_COMPLETE_GUIDE.md** — Bias reference

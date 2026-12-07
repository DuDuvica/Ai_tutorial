# Getting Started with Ai_tutorial

## 🚀 First Time Here? Start with These 3 Steps

### 1. **Read the README**
```bash
# Open and read README.md in your editor
# It has quick start, configuration options, and troubleshooting
```

### 2. **Pick Your Task**

| I want to... | Go to... |
|---------|----------|
| **Process a single Z→ee file** | README.md → "Quick Start" |
| **Merge multiple job outputs** | MERGE_WORKFLOW.md |
| **Apply sagitta bias** | SAGITTA_BIAS_COMPLETE_GUIDE.md |
| **Submit jobs to Condor/HPC** | CONDOR_README.md |
| **Understand merge bias** | A_COEFFICIENT_MERGE_BIAS_ANALYSIS.md |
| **Process datasets** | DATASET_PROCESSING_GUIDE.md or ZEE_DATASET_GUIDE.md |

### 3. **Run Your First Analysis**
```bash
# Navigate to tutorial directory
cd /data/dust/user/ludovica/CraigMacro/Tutorial_AI/Ai_tutorial

# Run AIZ.C with pT binning (simplest test)
root -l -b -q "AIZ(false)"

# Check output files
ls -lh AI_Z_Truth_*.root AI_*.pdf
```

---

## 📋 Common Workflows

### Workflow 1: Single File Analysis
**Goal**: Compute A0-A7 coefficients from one Z→ee file  
**Time**: ~30 seconds to 2 minutes (depending on file size)  
**Steps**:
1. Run: `root -l -b -q "AIZ(false)"`
2. Output: `AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root`
3. View: `open AI_A0_comparison.pdf` (and other PDFs)

**See**: README.md → "Quick Start"

---

### Workflow 2: Batch Processing (Condor)
**Goal**: Process 100+ Z→ee events across multiple jobs  
**Time**: Minutes (job submission) + hours (HPC processing)  
**Steps**:
1. Submit jobs: `./submit_zee_aiz_condor.py --njobs 100`
2. Wait for completion: `condor_q`
3. Merge results: `hadd AI_Z_*.root AI_Z_*_job*.root`
4. **FIX MERGE BIAS**: `root -l -b -q "recalculate_moments(\"AI_Z_*.root\")"`
5. View results: `root -l -b -q "display_AI(\"AI_Z_*.root\")"`

**See**: MERGE_WORKFLOW.md, CONDOR_README.md

---

### Workflow 3: Test Sagitta Bias Effect
**Goal**: Compare coefficients with and without momentum bias  
**Time**: ~1 minute per run  
**Steps**:
1. Run without bias: `root -l -b -q "AIZ(false)"`
2. Run with fixed bias: `applySagittaBias=true; root -l -b -q "AIZ(false)"`
3. Run with realistic bias: `applyRealisticSagittaBias=true; root -l -b -q "AIZ(false)"`
4. Compare: `display_AI("file1.root", "file2.root")`

**See**: SAGITTA_BIAS_COMPLETE_GUIDE.md, TEST_SAGITTA_BIAS_USAGE.md

---

## ⚠️ Critical Steps (Don't Skip!)

### Step 1: After Merging Files
```bash
# ALWAYS do this after hadd to fix A0-A7 normalization
root -l -b -q "recalculate_moments(\"merged_file.root\")"
```
❌ **Without this**: A0-A7 show values ~4× too large  
✅ **With this**: A0-A7 normalized correctly to ~1 or less

**See**: A_COEFFICIENT_MERGE_BIAS_ANALYSIS.md

### Step 2: Configure Before Running
Check these flags in AIZ.C before first run:
- `isY = false` (use `true` for rapidity binning)
- `test = false` (set `true` for quick testing)
- `normXS = true` (normalize by cross-section)
- `ifTrueOnly = true` (use truth-level leptons)
- `applySagittaBias = false` (unless you want sagitta bias)
- `FiducialCut = true` (apply fiducial cuts)

**See**: README.md → "Configuration Options"

---

## 🔍 Troubleshooting

| Problem | Solution | Reference |
|---------|----------|-----------|
| A0-A7 show values ~4 instead of ~1 | Run `recalculate_moments()` | A_COEFFICIENT_MERGE_BIAS_ANALYSIS.md |
| "ERROR: Both applySagittaBias..." | Disable one bias flag | README.md → "Mutual Exclusivity" |
| File not found error | Check path and spelling | README.md → "Troubleshooting" |
| Condor jobs not found | Check job status with `condor_q` | CONDOR_README.md |
| Merged file has wrong values | Forgot to run `recalculate_moments()` | MERGE_WORKFLOW.md |
| Output PDFs are empty/blank | File might not have histograms | Check ROOT file with `.ls` |

---

## 📚 Documentation Structure

```
Ai_tutorial/
├── README.md                           ← START HERE (unified index)
├── GETTING_STARTED.md                  ← You are here
├── MERGE_WORKFLOW.md                   ← Merge & recalculate
├── A_COEFFICIENT_MERGE_BIAS_ANALYSIS.md ← Why merge breaks coefficients
├── SAGITTA_BIAS_COMPLETE_GUIDE.md      ← All bias options
├── REALISTIC_SAGITTA_BIAS.md           ← Detailed bias implementation
├── REALISTIC_SAGITTA_QUICK_START.md    ← Quick bias reference
├── SAGITTA_BIAS_FLAG_PROTECTION.md     ← Bias flag conflicts
├── TEST_SAGITTA_BIAS_USAGE.md          ← Bias testing
├── DATASET_PROCESSING_GUIDE.md         ← Full workflow
├── ZEE_DATASET_GUIDE.md                ← Dataset setup
├── ZEE_ANALYSIS_README.md              ← Z analysis
├── CONDOR_README.md                    ← Job submission
├── DOCUMENTATION_REORGANIZATION.md     ← What was archived/deleted
├── _archive/                           ← Old working notes (reference only)
│   ├── [36 archived files]
│   └── ...
├── AIZ.C                               ← Main analysis macro
├── recalculate_moments.C               ← Merge bias fix
├── display_AI.C                        ← Coefficient comparison
├── TLVUtils.cxx                        ← Angular polynomials
└── [other macros and scripts]
```

---

## 🎯 Next Steps

1. **Just starting?**  
   → Read README.md sections 1-3 (Quick Start, Configuration, Common Tasks)

2. **Need to merge files?**  
   → Follow MERGE_WORKFLOW.md step-by-step

3. **Working with bias?**  
   → Check SAGITTA_BIAS_COMPLETE_GUIDE.md for your use case

4. **Running HPC jobs?**  
   → Start with CONDOR_README.md, then MERGE_WORKFLOW.md

5. **Setting up datasets?**  
   → See DATASET_PROCESSING_GUIDE.md or ZEE_DATASET_GUIDE.md

---

## 💡 Tips

- **Test locally first** before submitting 100+ Condor jobs  
  Use `test=true` for quick validation
  
- **Always run `recalculate_moments()`** after merging  
  This is the most common source of wrong A0-A7 values
  
- **Keep separate files for different bias scenarios**  
  Don't overwrite; use descriptive filenames
  
- **Check the archive** if you need historical context  
  But rely on core docs for current workflow

---

## 🆘 Still Stuck?

1. **Check README.md Troubleshooting table** (most common issues)
2. **Search in core documentation** (Ctrl+F for keywords)
3. **Look in `_archive/`** if you need implementation details
4. **Check ROOT file contents**: `root -l file.root` then `.ls`

Good luck! 🚀

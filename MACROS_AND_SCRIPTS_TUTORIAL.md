# Macros & Scripts Tutorial

Complete reference for all ROOT macros (.C), Python scripts (.py), and shell scripts (.sh) in the tutorial.

---

## 🔴 Core Analysis Macros

### AIZ.C — Main Analysis Macro ⭐

**Purpose**: Compute Z angular coefficients (A0-A7) and polynomial diagnostics from MicroTree files

**Function signature**:
```cpp
void AIZ(bool isY=false, int configuredPolynomialIndex=-1, 
         TString inputFile="", int startFileIdx=-1, int endFileIdx=-1, 
         int jobID=-1, bool forceOverride=true)
```

**Basic usage**:
```bash
# Analyze with pT binning
root -l -b -q "AIZ(false)"

# Analyze with |Y| (rapidity) binning
root -l -b -q "AIZ(true)"

# With polynomial P4 diagnostics
root -l -b -q "AIZ(false, 4)"

# With test mode (quick run on first N events)
root -l -b -q -e "test=true;" -e "AIZ(false)"
```

**Key configuration flags** (edit in AIZ.C before running):
| Flag | Type | Default | Purpose |
|------|------|---------|---------|
| `isY` | bool | false | true = |Y| binning; false = pT binning |
| `test` | bool | false | Quick run mode (fewer events) |
| `normXS` | bool | true | Normalize by cross-section |
| `ifTrueOnly` | bool | true | Use truth-level leptons only |
| `applySagittaBias` | bool | false | Apply fixed 0.4% momentum bias |
| `applyRealisticSagittaBias` | bool | false | Apply pT-dependent ATLAS bias |
| `sagittaBias_TeVinv` | double | 0.1 | Bias strength [TeV⁻¹] |
| `FiducialCut` | bool | true | Enable fiducial acceptance cuts |
| `zoomA4SensitivityLoss` | bool | false | Zoom A4 sensitivity plot |

**Outputs**:
- `AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root` (pT binning)
- `AI_Z_Truth_Zai_finalbinningPowheg_Y_NormXsec.root` (Y binning)
- PDF plots: `AI_A0_comparison.pdf`, `AI_A1_comparison.pdf`, ... (and more)
- Polynomial outputs if `polynomialIndex` is set

**Advanced usage**:
```bash
# Run with both biases disabled, using test mode
root -l -b -q -e "test=true; applySagittaBias=false; applyRealisticSagittaBias=false;" -e "AIZ(false);"

# Multiple polynomial indices (each run appends)
root -l -b -q "AIZ(false, 0)"
root -l -b -q "AIZ(false, 1)"
root -l -b -q "AIZ(false, 2)"
# All stored in same ROOT file if appendPolynomialOutputs=true

# Custom input file
root -l -b -q "AIZ(false, -1, \"custom_file.root\")"
```

**See also**: README.md, GETTING_STARTED.md, SAGITTA_BIAS_COMPLETE_GUIDE.md

---

### recalculate_moments.C — Merge Bias Fix ⭐⭐

**Purpose**: Fix A0-A7 coefficient normalization after merging files with `hadd`

**Function signatures**:
```cpp
void recalculate_moments(const char* filename)      // Single file
void recalculate_moments_batch()                    // Multiple hardcoded files
```

**Usage**:

```bash
# Fix a single merged file (MOST COMMON)
root -l -b -q "recalculate_moments(\"AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root\")"

# Fix multiple standard files
root -l -b -q "recalculate_moments_batch()"
```

**When to use**: 
⚠️ **ALWAYS** after merging files with `hadd`

```bash
# Workflow:
hadd merged.root job_001.root job_002.root ... job_100.root
root -l -b -q "recalculate_moments(\"merged.root\")"  ← Don't forget this!
```

**What it fixes**:
- A0-A7 coefficients (recalculates from stored numerators)
- Moment-based histograms (P0_moment, P1_moment, etc.)
- pT mean histograms (uses TProfile for correct merge)

**Output**: Modified file in-place (no new file created)

**See also**: MERGE_WORKFLOW.md, A_COEFFICIENT_MERGE_BIAS_ANALYSIS.md

---

### display_AI.C — Coefficient Comparison Viewer ⭐

**Purpose**: Display and compare angular coefficients from multiple ROOT files side-by-side

**Function signature**:
```cpp
void display_AI(const char* file1 = "", const char* file2 = "", const char* file3 = "")
```

**Usage**:

```bash
# Display single file
root -l -b -q "display_AI(\"file.root\")"

# Compare two files
root -l -b -q "display_AI(\"file1.root\", \"file2.root\")"

# Compare three files
root -l -b -q "display_AI(\"file1.root\", \"file2.root\", \"file3.root\")"

# Full path
root -l -b -q "display_AI(\"/full/path/to/file.root\")"
```

**Features**:
- Automatic log scale on x-axis if filename contains `_pT_`
- Compares A0-A7 and their numerators
- Generates PDF files for each coefficient
- Creates summary canvas with all coefficients

**Outputs**:
- `AI_A0_comparison.pdf`, `AI_A1_comparison.pdf`, ... (coefficient comparisons)
- `AI_A0_numerator_comparison.pdf`, ... (numerator comparisons)
- `AI_all_coefficients_summary.pdf` (all coefficients on one canvas)

**Examples**:

```bash
# Compare no-bias vs with-bias
root -l -b -q "display_AI(\"file_no_bias.root\", \"file_with_bias.root\")"

# Compare before and after recalculate_moments
root -l -b -q "display_AI(\"old_file.root\", \"fixed_file.root\")"

# Compare Y and pT binning
root -l -b -q "display_AI(\"file_Y_binning.root\", \"file_pT_binning.root\")"
```

**See also**: README.md, GETTING_STARTED.md

---

### test_sagitta_bias_simple.C — Bias Testing & Comparison

**Purpose**: Compare coefficients with different bias scenarios (no bias, fixed 0.4%, realistic pT-dependent)

**Function signature**:
```cpp
void test_sagitta_bias_simple(const char* file1="", const char* file2="", 
                              const char* file3="", const char* prefix="")
```

**Usage**:

```bash
# Default comparison (loads hardcoded files)
root -l -b -q test_sagitta_bias_simple.C

# Two-file comparison
root -l -b -q "test_sagitta_bias_simple(\"file_no_bias.root\", \"file_with_bias.root\")"

# Three-file comparison
root -l -b -q "test_sagitta_bias_simple(\"file_no_bias.root\", \"file_fixed_bias.root\", \"file_realistic_bias.root\")"

# With custom output prefix
root -l -b -q "test_sagitta_bias_simple(\"f1.root\", \"f2.root\", \"f3.root\", \"my_comparison\")"
```

**Outputs**:
- `sagitta_bias_test.pdf` (default) or `{prefix}_sagitta_bias_test.pdf`
- Shows coefficient distributions for each scenario
- Difference canvases if more than one file

**Workflow example**:

```bash
# Generate three files with different bias scenarios
root -l -b -q "AIZ(false)"                                            # No bias
root -l -b -q -e "applySagittaBias=true;" -e "AIZ(false)"            # Fixed bias
root -l -b -q -e "applyRealisticSagittaBias=true;" -e "AIZ(false)"   # Realistic bias

# Compare them
root -l -b -q "test_sagitta_bias_simple(\"file1.root\", \"file2.root\", \"file3.root\")"
```

**See also**: TEST_SAGITTA_BIAS_USAGE.md, SAGITTA_BIAS_COMPLETE_GUIDE.md

---

## 🟡 Utility Macros

### CompareAIZProjections.C — Projection Viewer

**Purpose**: Compare AIZ polynomial projections and observables

**Usage**:
```bash
root -l -b -q "CompareAIZProjections.C(\"file.root\", true)"
```

**Outputs**: Comparison plots of polynomial projections

---

### CoefficientClosureTests.C — Closure Testing

**Purpose**: Validate coefficient calculations with closure tests

**Usage**:
```bash
root -l -b -q CoefficientClosureTests.C
```

**Purpose**: Verify that generated coefficients accurately represent angular distributions

---

### NtupleLukas.C — NTuple Processing

**Purpose**: Process Lukas-format ntuples (data format utility)

**Usage**: Typically loaded as library
```bash
root -l -b -q -e ".L NtupleLukas.C" -e "AIZ(false);"
```

---

### collinsSoperFrame.C — Kinematic Calculations

**Purpose**: Collins-Soper frame transformations and angle calculations

**Usage**: Included automatically in AIZ.C

**Function**: Computes `cos(theta)` and `phi` for Z bosons

---

### AIZ_dataset_wrapper.C — Dataset Processing Wrapper

**Purpose**: Wrapper to process AIZ.C on dataset files

**Usage**:
```bash
root -l -b -q "AIZ_dataset_wrapper.C(jobID, startIdx, endIdx)"
```

**Parameters**:
- `jobID`: Job identifier
- `startIdx`, `endIdx`: File index range

---

## 🔵 Python Scripts

### submit_zee_aiz_condor.py — Condor Job Submission ⭐

**Purpose**: Submit batch of Z→ee analysis jobs to Condor HPC

**Usage**:

```bash
# Submit 100 jobs with pT binning
python submit_zee_aiz_condor.py --njobs 100 --isY false

# Submit with Y binning
python submit_zee_aiz_condor.py --njobs 100 --isY true

# With specific configuration
python submit_zee_aiz_condor.py --njobs 100 --isY false --normXS true --test false
```

**Options**:
```
--njobs N          Number of jobs to submit (default: 100)
--isY true/false   Rapidity (true) or pT (false) binning (default: false)
--normXS true/false   Cross-section normalization (default: true)
--test true/false     Test mode - quick runs (default: false)
--applySagittaBias true/false   Fixed 0.4% bias (default: false)
--applyRealisticSagittaBias true/false   pT-dependent bias (default: false)
```

**Output**:
- Submits jobs to Condor queue
- Job logs in `condor_logs/`
- Output ROOT files: `AI_Z_*.root`

**Workflow**:

```bash
# 1. Submit jobs
python submit_zee_aiz_condor.py --njobs 100 --isY false

# 2. Monitor progress
condor_q

# 3. After completion, merge results
hadd AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root \
     AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec_job*.root

# 4. Fix merge bias (CRITICAL!)
root -l -b -q "recalculate_moments(\"AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root\")"

# 5. View results
root -l -b -q "display_AI(\"AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root\")"
```

**See also**: CONDOR_README.md, MERGE_WORKFLOW.md

---

### submit_dataset_aiz_condor.py — Dataset Batch Processing

**Purpose**: Submit jobs to process dataset files on Condor

**Usage**:

```bash
# Submit dataset processing jobs
python submit_dataset_aiz_condor.py --njobs 50 --dataset zee
```

**Options**:
Similar to submit_zee_aiz_condor.py, but for dataset-specific processing

---

### analyze_dataset.py — Dataset Analysis

**Purpose**: Analyze Z→ee dataset files

**Usage**:

```bash
python analyze_dataset.py --input dataset.root --output analysis.root
```

---

### plot_pT_sagitta_analysis.py — Sagitta Bias Plotting

**Purpose**: Create plots comparing pT sagitta bias effects

**Usage**:

```bash
python plot_pT_sagitta_analysis.py --file coefficient_file.root
```

**Output**: Sagitta bias analysis plots

---

### calculate_acceptance.py — Acceptance Calculation

**Purpose**: Calculate fiducial acceptance and efficiency

**Usage**:

```bash
python calculate_acceptance.py --config config.py
```

---

## 🟢 Shell Scripts

### run_aiz_zee_condor.sh — Zee Condor Runner ⭐

**Purpose**: End-to-end script for Zee analysis on Condor: submit, wait, merge, recalculate

**Usage**:

```bash
./run_aiz_zee_condor.sh
```

**What it does**:
1. Submits jobs via Python script
2. Monitors job status
3. Waits for completion
4. Merges all outputs
5. Runs recalculate_moments
6. Displays results

**Configuration**: Edit variables at top of script

---

### merge_aiz_results.sh — Smart Merge & Recalculate ⭐

**Purpose**: Merge job results and automatically fix merge bias

**Usage**:

```bash
./merge_aiz_results.sh
```

**What it does**:
1. Checks for output files
2. Merges with `hadd`
3. Runs `recalculate_moments`
4. Verifies merge success
5. Reports statistics

**See also**: MERGE_WORKFLOW.md

---

### run_all_polynomials.sh — Multi-Polynomial Runner

**Purpose**: Run AIZ.C with all polynomial indices (P0-P7) automatically

**Usage**:

```bash
./run_all_polynomials.sh
```

**What it does**:
1. Runs AIZ(false, 0)
2. Runs AIZ(false, 1)
3. ...
4. Runs AIZ(false, 7)
All outputs stored in same file

---

### run_sagitta_bias_test.sh — Bias Test Runner

**Purpose**: Run complete sagitta bias validation suite

**Usage**:

```bash
./run_sagitta_bias_test.sh
```

**What it does**:
1. Generates file without bias
2. Generates file with fixed bias
3. Generates file with realistic bias
4. Compares coefficients

---

### run_sagitta_test.sh — Quick Sagitta Test

**Purpose**: Quick validation of sagitta bias implementation

**Usage**:

```bash
./run_sagitta_test.sh
```

---

### run_aiz_dataset_job.sh — Dataset Job Wrapper

**Purpose**: Runs AIZ.C on dataset files in batch environment

**Usage**: Usually called by Condor, not directly

```bash
./run_aiz_dataset_job.sh jobID startIdx endIdx
```

---

### ZEE_COMMANDS.sh — Command Reference

**Purpose**: Quick reference of common commands

**Usage**:

```bash
# View all commands
cat ZEE_COMMANDS.sh

# Source it to use commands
source ZEE_COMMANDS.sh
```

**Contents**: Example commands for common workflows

---

### CONDOR_QUICKREF.sh — Condor Quick Reference

**Purpose**: Quick reference for Condor commands

**Usage**:

```bash
# View quick reference
cat CONDOR_QUICKREF.sh

# Check job status
condor_q

# Remove job
condor_rm jobID
```

---

### QUICK_START_MERGE.sh — Automated Merge Workflow

**Purpose**: One-script merge and recalculate

**Usage**:

```bash
./QUICK_START_MERGE.sh
```

**Equivalent to**:
```bash
hadd merged.root *.root
root -l -b -q "recalculate_moments(\"merged.root\")"
```

---

### trace_file_example.sh — File Tracing

**Purpose**: Example of tracing how files are generated

**Usage**:

```bash
# View example
cat trace_file_example.sh

# Run to understand file generation
./trace_file_example.sh
```

---

## 📋 Usage Quick Reference

| Task | Use This | Command |
|------|----------|---------|
| **Single file analysis** | AIZ.C | `root -l -b -q "AIZ(false)"` |
| **Batch on Condor** | submit_zee_aiz_condor.py | `python submit_zee_aiz_condor.py --njobs 100` |
| **Merge files** | merge_aiz_results.sh | `./merge_aiz_results.sh` |
| **Fix merge bias** | recalculate_moments.C | `root -l -b -q "recalculate_moments(\"file.root\")"` |
| **View coefficients** | display_AI.C | `root -l -b -q "display_AI(\"file.root\")"` |
| **Test sagitta bias** | test_sagitta_bias_simple.C | `root -l -b -q "test_sagitta_bias_simple(\"f1.root\", \"f2.root\")"` |
| **Run all polynomials** | run_all_polynomials.sh | `./run_all_polynomials.sh` |
| **Full Condor workflow** | run_aiz_zee_condor.sh | `./run_aiz_zee_condor.sh` |

---

## 🔗 Related Documentation

- **README.md** — Main index and quick start
- **GETTING_STARTED.md** — Step-by-step workflows
- **MERGE_WORKFLOW.md** — Complete merge process
- **CONDOR_README.md** — HPC job submission details
- **SAGITTA_BIAS_COMPLETE_GUIDE.md** — All bias options
- **TEST_SAGITTA_BIAS_USAGE.md** — Bias testing guide

---

## 💡 Tips

✅ **Always run recalculate_moments after merging**
```bash
hadd merged.root *.root
root -l -b -q "recalculate_moments(\"merged.root\")"  # Don't forget!
```

✅ **Use test mode for quick validation**
```bash
root -l -b -q -e "test=true;" -e "AIZ(false)"  # Runs faster on small dataset
```

✅ **Monitor Condor jobs**
```bash
watch condor_q           # Continuously monitor
condor_q -nobatch        # Detailed status
```

✅ **Keep output files organized**
```bash
# Use descriptive naming
mv AI_Z_*.root results_no_bias/
mv AI_Z_*_job*.root results_no_bias/jobs/
```

❌ **Don't forget recalculate_moments** — Without it, A0-A7 values are ~4× too large

❌ **Don't enable both bias flags** — They're mutually exclusive

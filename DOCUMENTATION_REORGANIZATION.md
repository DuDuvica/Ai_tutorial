# Documentation Reorganization Summary

## What Changed

The tutorial directory had **70 markdown files** causing confusion and duplication. This has been reorganized into:

- **12 core documentation files** (kept, simplified, up-to-date)
- **36 archived working notes** (moved to `_archive/` for reference)
- **22 redundant files** (deleted entirely)

---

## Core Documentation (12 Files)

### Entry Point
- **README.md** ← **START HERE** (unified index with quick start and troubleshooting)

### Workflow & Merging
- **MERGE_WORKFLOW.md** — Complete workflow: single file → merge → recalculate
- **A_COEFFICIENT_MERGE_BIAS_ANALYSIS.md** — Technical explanation of merge bias and fix

### Sagitta Bias
- **SAGITTA_BIAS_COMPLETE_GUIDE.md** — Comprehensive reference for all bias options
- **REALISTIC_SAGITTA_BIAS.md** — Details of pT-dependent ATLAS-like bias implementation
- **REALISTIC_SAGITTA_QUICK_START.md** — Quick reference for realistic bias usage
- **SAGITTA_BIAS_FLAG_PROTECTION.md** — Ensuring bias flags don't interfere with each other
- **TEST_SAGITTA_BIAS_USAGE.md** — Testing framework for validating bias effects

### Dataset & Condor
- **DATASET_PROCESSING_GUIDE.md** — Complete data processing workflow
- **ZEE_DATASET_GUIDE.md** — Z→ee dataset configuration and setup
- **ZEE_ANALYSIS_README.md** — Z boson analysis setup
- **CONDOR_README.md** — HPC job submission and batch processing

---

## What Was Archived (36 files)

All moved to `_archive/` for reference if needed:

**A Coefficient Fixes & Analysis:**
- 3WAY_COMPARISON_UPDATE.md
- A3_Sagitta_Bias_Brainstorm.md
- A_COEFFICIENT_ANALYSIS_ISSUE.md
- A_COEFFICIENT_BIN_BY_BIN_ANALYSIS.md
- A_COEFFICIENT_FIX_IMPLEMENTATION.md
- A_COEFFICIENT_FIX_QUICKSTART.md
- A_COEFFICIENT_FIX_VISUAL_SUMMARY.md
- ANSWER_TO_COEFFICIENT_ISSUE.md
- SESSION_SUMMARY_A_COEFFICIENT_FIX.md

**Merge Workflow (Early Versions):**
- QUICK_START_MERGE_GUIDE.md
- QUICK_START_MERGE_IMPROVEMENTS.md
- QUICK_START_MERGE_INDEX.md
- QUICK_START_MERGE_SUMMARY.md
- QUICK_START_MERGE_UNDERSTANDING.md

**Canvas & Visualization (Outdated):**
- CANVAS_REMOVAL_IMPLEMENTATION.md
- CANVAS_REMOVAL_QUICKSTART.md
- CANVAS_STORAGE_ANALYSIS.md
- COEFFICIENT_DIFFERENCES_CANVAS.md

**Configuration & Diagnostic Indices:**
- BIAS_UPDATE_LOG.md
- CONDOR_FIX_SUMMARY.md
- FILE_TRACING_GUIDE.md
- FILE_TRACING_SUMMARY.md
- IMPLEMENTATION_CHECKLIST.md
- IMPLEMENTATION_SUMMARY_BIN_BY_BIN.md
- IMPLEMENTATION_SUMMARY_POLYNOMIAL_DIAGNOSTICS.md
- IMPROVEMENTS_POLYNOMIAL_DIAGNOSTICS.md
- INDEX_A_COEFFICIENT_FIX.md
- INDEX_POLYNOMIAL_DIAGNOSTICS.md
- MULTI_FILE_PROCESSING_UPGRADE.md
- NAMING_CLARIFICATION.md
- POLYNOMIAL_DIAGNOSTICS_CHECKLIST.md
- POLYNOMIAL_DIAGNOSTICS_PARALLEL_JOBS.md
- PT_ELECTRON_MERGE_BIAS_DISCOVERED.md
- QUICK_REFERENCE_POLYNOMIAL_MERGE.md
- SESSION_SUMMARY.md

---

## What Was Deleted (22 files)

**Duplicate/Redundant Content:**
- A4_SENSITIVITY_PROPOSAL.md (covered in A_COEFFICIENT_MERGE_BIAS_ANALYSIS.md)
- A4_SUMW_EXPLANATION.md (covered in SAGITTA_BIAS_COMPLETE_GUIDE.md)
- AIZ_MERGE_PARALLEL_JOBS_EXPLAINED.md (covered in MERGE_WORKFLOW.md)
- AIZ_vs_TLVUtils_Differences_And_Changes.md (not relevant to current workflow)
- BIAS_LABEL_IMPROVEMENTS.md (redundant with BIAS_LABEL_QUICK_REF.md)
- BIAS_LABEL_QUICK_REF.md (archived for reference)
- CHARGE_SEPARATED_PT_IMPLEMENTATION.md (covered in README.md features)
- COMMAND_EXPLANATION.md (covered in README.md examples)
- CONDOR_SYSTEM_SUMMARY.md (covered in CONDOR_README.md)
- CONFIGURABLE_OPTIONS.md (covered in README.md)
- DATASET_COMPLETE_SETUP.md (covered in DATASET_PROCESSING_GUIDE.md)
- DELTAP_T_QUICK_START.md (feature discussed in README.md)
- DELTAP_T_VISUAL_GUIDE.md (archived for reference)
- DELTAP_T_VS_PT_FEATURE.md (feature discussed in README.md)
- ExplainAIZ.md (covered in README.md)
- FINAL_CONFIGURATION_REPORT.md (too detailed, covered by focused docs)
- PolynomialDiagnostics.md (content merged into README.md)
- POLYNOMIAL_DIAGNOSTICS_PARALLEL_JOBS.md (covered in MERGE_WORKFLOW.md)
- QUICKSTART_pT_Analysis.md (covered in README.md)
- README_MERGE_BIAS.md (covered in MERGE_WORKFLOW.md + A_COEFFICIENT_MERGE_BIAS_ANALYSIS.md)
- REALISTIC_SAGITTA_IMPLEMENTATION_SUMMARY.md (covered in REALISTIC_SAGITTA_BIAS.md)
- UNDERSTANDING_MERGE_BIAS_CORRECTIONS.md (covered in A_COEFFICIENT_MERGE_BIAS_ANALYSIS.md)
- TUTORIAL.md (W-analysis specific, not relevant to Z tutorial)

---

## How to Find What You Need

| I want to... | Go to... |
|---------|----------|
| Get started quickly | **README.md** |
| Understand merge workflow | **MERGE_WORKFLOW.md** |
| Learn about merge bias | **A_COEFFICIENT_MERGE_BIAS_ANALYSIS.md** |
| Use sagitta bias | **SAGITTA_BIAS_COMPLETE_GUIDE.md** or **REALISTIC_SAGITTA_QUICK_START.md** |
| Submit jobs to Condor | **CONDOR_README.md** |
| Set up data processing | **DATASET_PROCESSING_GUIDE.md** or **ZEE_DATASET_GUIDE.md** |
| Run Z analysis | **ZEE_ANALYSIS_README.md** |

---

## Important Note

The **`_archive/`** directory is preserved in case you need to reference old working notes, brainstorms, or implementation details. Files there are **not** part of the active tutorial but may be useful for understanding the development history.

If you need something from the archive, it's available, but the **12 core files above are the authoritative reference**.

---

## Benefits of This Reorganization

✅ **Cleaner navigation** — 12 focused files instead of 70 overlapping ones  
✅ **Reduced confusion** — No more duplicate/contradictory information  
✅ **Faster onboarding** — New users start with README.md  
✅ **Easier maintenance** — Updates only need to happen in one place  
✅ **Historical record** — Old docs still available in `_archive/`  

---

## Next Steps

1. **Read README.md** for quick start and overview
2. **Pick a task** from the core documentation
3. **Reference as needed** — links within docs point to other relevant sections
4. If you find **outdated information**, please report it so the core docs stay current

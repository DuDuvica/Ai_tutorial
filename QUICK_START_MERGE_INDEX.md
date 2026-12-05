# QUICK_START_MERGE.sh - Documentation Index

## 📚 Complete Documentation Set

### Quick References
1. **[QUICK_START_MERGE_GUIDE.md](QUICK_START_MERGE_GUIDE.md)** ⭐ **START HERE**
   - Full explanation of what the script does
   - Three types of merge bias & solutions
   - Understanding A4_sumW messages
   - Typical output walkthrough
   - Troubleshooting guide
   - **Best for**: Understanding the whole process

2. **[QUICK_START_MERGE_UNDERSTANDING.md](QUICK_START_MERGE_UNDERSTANDING.md)**
   - What QUICK_START_MERGE.sh does (step by step)
   - Understanding the output messages
   - Key findings & action items
   - Technical details
   - **Best for**: Understanding specific output messages

3. **[A4_SUMW_EXPLANATION.md](A4_SUMW_EXPLANATION.md)**
   - Deep dive into A4_sumW_b and A4_sumW_ histograms
   - Why they appear as "missing companion histograms"
   - Why this is actually OK
   - Technical comparison with Moment objects
   - How the fix works
   - **Best for**: Understanding the false positive warning

### Implementation Details
4. **[QUICK_START_MERGE_IMPROVEMENTS.md](QUICK_START_MERGE_IMPROVEMENTS.md)**
   - What was improved in recalculate_moments.C
   - Before/after output comparison
   - File status checks
   - Checklist for next steps
   - **Best for**: Understanding recent changes

---

## Quick Answer Guide

### "What does QUICK_START_MERGE.sh do?"
→ **[QUICK_START_MERGE_GUIDE.md - What The Script Does](#)**

### "What are these skip messages about?"
→ **[A4_SUMW_EXPLANATION.md - Full Explanation](#)**

### "Is the output correct?"
→ **[QUICK_START_MERGE_GUIDE.md - Common Scenarios](#)**

### "What do I do if it fails?"
→ **[QUICK_START_MERGE_GUIDE.md - Troubleshooting Guide](#)**

### "What changed recently?"
→ **[QUICK_START_MERGE_IMPROVEMENTS.md - What Was Improved](#)**

### "How does merge bias work?"
→ **[QUICK_START_MERGE_GUIDE.md - Three Types of Merge Bias](#)**

---

## The Three Types of Merge Bias (Quick Summary)

### TYPE 1: Moment Histograms ✅ FIXED
**Problem**: Summing means instead of events
**Solution**: Recalculate from sumW and sumWX components
**Status**: 121 out of 121 successfully corrected

### TYPE 2: Coefficient Ratios ✅ FIXED
**Problem**: Summing ratios instead of components
**Solution**: Recalculate from numerator/denominator
**Status**: Included in TYPE 1 (Moment objects)

### TYPE 3: Mean pT Histograms ⏳ WAITING
**Problem**: 30x bias from summing 30 means
**Solution**: Use TProfile (automatic correct merge)
**Status**: AIZ.C ready, need new job runs

---

## Understanding A4_sumW Messages (Quick Answer)

```
✗ Skipping A4_sumW_b (missing companion histograms)
✗ Skipping A4_sumW_ (missing companion histograms)
```

**What this means**: 
- These are standalone histograms, not Moment companions
- Script tries to process them, correctly identifies they're not Moment objects
- Gracefully skips them (which is correct - they don't need correction)

**Is it a problem?**: No. Working as intended.

**Can I eliminate the messages?**: Yes. Already fixed in latest version - no more messages!

**Why were they appearing?**: The old detection filter was too broad.

**More details**: → **[A4_SUMW_EXPLANATION.md](#)**

---

## File Purpose Overview

| File | What It Does | Key Points |
|------|--------------|-----------|
| **QUICK_START_MERGE.sh** | Orchestration script | Runs merge + correction in sequence |
| **merge_aiz_results.sh** | Merges 30 job outputs | Uses `hadd` to combine files |
| **recalculate_moments.C** | Corrects merge bias | Fixes 121 Moment histograms |
| **AIZ.C** | Produces job output | Now uses TProfile for pT |
| **recalculate_moments.C** | (Updated) Better filtering | Excludes A4_sumW, verifies TProfile |

---

## Recent Changes

### recalculate_moments.C Improvements (Commit 807ca8d)

✅ **Added A4_sumW filter**
- Eliminates false "missing companion histograms" messages
- Now correctly identifies 121 Moment objects (not 123)
- More specific: `!name.BeginsWith("A4_sumW")`

✅ **Updated TYPE 3 handling**
- Replaced pT correction attempt (which requires count histograms)
- With TProfile verification (which is automatic)
- Clear message: "TProfile merge is automatic - no correction needed!"

✅ **Better status reporting**
- Shows number of verified pT bins
- Explains TProfile behavior
- Clearer next steps

---

## Expected Output (After Latest Updates)

```
Processing file: AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root
==========================================
Found 121 Moment objects to recalculate:
  ✓ Recalculated P0_moment_vs_deltaEta
  ✓ Recalculated P0_signAsym_vs_deltaEta
  ... (119 more) ...
Corrected 121 Moment histogram(s)

Verifying TYPE 3: Mean pT histograms (TProfile)...
  ✓ Verified pT_elec_plus_vs_eta (45/50 bins with data)
  ✓ Verified pT_elec_minus_vs_eta (45/50 bins with data)
  ✓ Verified pT_elec_plus_vs_Y (10/10 bins with data)
  ✓ Verified pT_elec_minus_vs_Y (10/10 bins with data)

✓ 4 pT histogram(s) verified
  TProfile merge is automatic - no correction needed!
✓ File updated successfully!
```

**Key improvements**:
- ✅ No A4_sumW false positive messages
- ✅ Clear count of Moment objects (121, not 123)
- ✅ TProfile verification instead of attempted correction
- ✅ Clearer explanation of what's happening

---

## Usage

### Run the full merge process
```bash
./QUICK_START_MERGE.sh
```

### Just do the merge
```bash
./merge_aiz_results.sh
```

### Just do the moment correction
```bash
root -l -b -q -e '.L recalculate_moments.C' -e 'recalculate_moments_batch();'
```

### Verify results
```bash
root -l -b -q -e "TFile *f = TFile::Open('AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root'); f->ls();"

# Or run analysis
./check_merge_status.sh AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root
```

---

## Common Questions Answered

### Q1: "What are those skip messages?"
**A**: False positives for A4_sumW histograms. They're harmless but have been fixed in the latest version.
→ **[A4_SUMW_EXPLANATION.md](#)**

### Q2: "Should I see 'missing companion histograms' messages?"
**A**: Not in the latest version! If you do, update recalculate_moments.C.
→ **[QUICK_START_MERGE_IMPROVEMENTS.md](#)**

### Q3: "What are these 121 Moment objects?"
**A**: Polynomial basis functions P0-P7 and their related computations. Each has ~15 related histograms.
→ **[QUICK_START_MERGE_GUIDE.md - TYPE 1](#)**

### Q4: "Do I need count histograms for pT?"
**A**: No! TProfile handles it automatically. The old approach needed them, but new one doesn't.
→ **[QUICK_START_MERGE_GUIDE.md - TYPE 3](#)**

### Q5: "What's the merge bias and why do we need to fix it?"
**A**: When hadd merges files, it sums values directly. For means and ratios, this is wrong.
→ **[QUICK_START_MERGE_GUIDE.md - Three Types of Merge Bias](#)**

### Q6: "Can I run this script repeatedly?"
**A**: Yes! Each run reads the merged files and updates them. Safe to run multiple times.

### Q7: "What's the difference between old and new TProfile?"
**A**: Old: Manual mean calculation, needed count histograms. New: Automatic, TProfile handles merge.
→ **[QUICK_START_MERGE_GUIDE.md - TYPE 3](#)**

### Q8: "How long does it take?"
**A**: Merge: 2-5 min. Moment correction: 10-20 sec. Total: ~3-6 minutes.
→ **[QUICK_START_MERGE_GUIDE.md - Performance Expectations](#)**

---

## Decision Tree

```
I want to understand...
│
├─ The whole process
│  └─→ [QUICK_START_MERGE_GUIDE.md]
│
├─ Specific output messages
│  └─→ [QUICK_START_MERGE_UNDERSTANDING.md]
│
├─ The A4_sumW skip messages
│  └─→ [A4_SUMW_EXPLANATION.md]
│
├─ What was improved
│  └─→ [QUICK_START_MERGE_IMPROVEMENTS.md]
│
├─ How to fix a problem
│  └─→ [QUICK_START_MERGE_GUIDE.md - Troubleshooting]
│
└─ Merge bias in detail
   └─→ [QUICK_START_MERGE_GUIDE.md - Three Types]
```

---

## Technical Architecture

### Data Flow
```
30 AIZ.C jobs (100 MB each)
        ↓
./merge_aiz_results.sh (uses hadd)
        ↓
Merged file (~90 MB) with merge bias
        ↓
recalculate_moments.C
        ├─ TYPE 1: Recalculate 121 Moment histograms
        ├─ TYPE 2: (Included in TYPE 1)
        └─ TYPE 3: Verify 4 pT TProfile histograms
        ↓
Merged file (~90 MB) with correct data
```

### Moment Object Structure
```
Each Moment has 5 related histograms:
- mean (recalculated from sumW, sumWX)
- sumW (sum of weights)
- sumWX (sum of weight × value)
- sumW2X (sum of weight² × value)
- sumW2X2 (sum of weight² × value²)

Formula: mean = sumWX / sumW
Error: computed from variance formula
```

---

## Related Documents

**In This Repository**:
- [QUICK_START_MERGE.sh](QUICK_START_MERGE.sh) - The script itself
- [recalculate_moments.C](recalculate_moments.C) - The correction macro
- [AIZ.C](AIZ.C) - Job producer (has TProfile for pT)
- [check_merge_status.sh](check_merge_status.sh) - Merge verification tool

**Analysis Tools**:
- [CompareAIZProjections.C](CompareAIZProjections.C) - Compare merged outputs
- [PolynomialDiagnostics.md](PolynomialDiagnostics.md) - Polynomial analysis

---

## Checklist

After running QUICK_START_MERGE.sh:

- [ ] Script completes without errors
- [ ] 3 merged .root files created
- [ ] 121 Moment objects successfully recalculated
- [ ] pT histograms verified (or noted as not found)
- [ ] File sizes reasonable (~90 MB each for merged files)
- [ ] Can open files with ROOT without errors

---

## Support

**Problem?** Check the **[Troubleshooting Guide](#)** in QUICK_START_MERGE_GUIDE.md

**Confused?** Read **[QUICK_START_MERGE_GUIDE.md](#)** for complete explanation

**Want details?** Check specific documentation above based on your question

**Found a bug?** File an issue with output from the script

---

## Summary

The `QUICK_START_MERGE.sh` workflow is designed to:

1. ✅ Combine 30 parallel job outputs efficiently
2. ✅ Correct merge bias in 121 Moment histograms
3. ✅ Verify pT histograms are properly stored
4. ✅ Produce analysis-ready ROOT files

**Current Status**: ✅ Working correctly with improved error handling

**Next Step**: Run jobs with new TProfile version for even better pT handling

---

**Last Updated**: 2026-12-05 (after recalculate_moments.C improvements)

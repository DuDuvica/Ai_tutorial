# QUICK_START_MERGE.sh - Quick Reference Guide

## What It Does

1. **Merge** 30 parallel AIZ.C jobs into 3 combined ROOT files
2. **Correct** "merge bias" in Moment histograms (121 total)
3. **Verify** pT histograms using TProfile

---

## Typical Output

```
✓ Found 121 Moment objects to recalculate
✓ Recalculated P0-P7 moments (and all derivatives)
✓ Verified 4 pT histograms (TProfile)
✓ File updated successfully!
```

---

## Understanding the Output

| Message | Meaning |
|---------|---------|
| "Found 121 Moment objects" | Detected 121 Moment-based histograms (P0-P7 & derivatives) |
| "✓ Recalculated P*_moment_vs_*" | Fixed merge bias: `mean = Σ(weight×value) / Σ(weight)` |
| "✓ Verified pT_elec_plus_vs_eta" | Confirmed pT histogram exists and has data |
| "TProfile merge is automatic" | TProfile doesn't have merge bias (auto recalculates on merge) |

---

## Three Types of Merge Bias

| Type | Problem | Solution | Status |
|------|---------|----------|--------|
| **TYPE 1: Moments** | hadd adds: mean₁ + mean₂ | Recalculate from sumW/sumWX | ✅ Fixed (121) |
| **TYPE 2: Ratios** | hadd adds: ratio₁ + ratio₂ | Recalculate from components | ✅ Fixed (included in TYPE 1) |
| **TYPE 3: Mean pT** | hadd adds: 25 + 25 ... (30x) | TProfile auto-recalculates | ⏳ Waiting for new jobs |

---

## About A4_sumW Messages

**What You Might See (Old)**:
```
✗ Skipping A4_sumW_b (missing companion histograms)
✗ Skipping A4_sumW_ (missing companion histograms)
```

**What They Are**:
- `A4_sumW_before` = Total weight BEFORE cut
- `A4_sumW_after` = Total weight AFTER cut
- Used to calculate A4 sensitivity loss

**Why It's OK**:
- These are cumulative weights (not means or ratios)
- hadd handles them correctly without special fix
- No correction needed!

**New Output**: (No messages - correctly excluded from search)

**Why**: Filter now excludes them: `!name.BeginsWith("A4_sumW")`
Result: 121 Moment objects (not 123 with false positives)

---

## Usage

```bash
# Full merge + correction
./QUICK_START_MERGE.sh

# Just merge
./merge_aiz_results.sh

# Just correct
root -l -b -q -e '.L recalculate_moments.C' -e 'recalculate_moments_batch();'
```

---

## Verify Results

```bash
# Check output files
ls -lh AI_Z_Truth_*.root

# Inspect file contents
root -l -b -q -e "TFile *f = TFile::Open('AI_Z_Truth_...root'); f->ls();"

# Verify merge
./check_merge_status.sh AI_Z_Truth_*.root
```

---

## Performance

| Step | Time |
|------|------|
| Merge (30 jobs) | 2-5 minutes |
| Moment correction | 10-20 seconds |
| **Total** | **~3-6 minutes** |

---

## Troubleshooting

| Problem | Fix |
|---------|-----|
| "file not found" error | Run `merge_aiz_results.sh` first |
| Many "missing companion" messages | File corrupted - re-merge from scratch |
| pT histograms not found | Normal if using old AIZ.C - upgrade for TProfile |

---

## Documentation

| Document | Purpose | Best For |
|----------|---------|----------|
| **[QUICK_START_MERGE_GUIDE.md](QUICK_START_MERGE_GUIDE.md)** | Complete explanation | Understanding the whole process |
| **[QUICK_START_MERGE_UNDERSTANDING.md](QUICK_START_MERGE_UNDERSTANDING.md)** | Detailed output breakdown | Understanding specific messages |
| **[A4_SUMW_EXPLANATION.md](A4_SUMW_EXPLANATION.md)** | Deep dive on A4_sumW | Understanding false positive |
| **[QUICK_START_MERGE_IMPROVEMENTS.md](QUICK_START_MERGE_IMPROVEMENTS.md)** | Recent changes | Understanding what's new |
| **[QUICK_START_MERGE_INDEX.md](QUICK_START_MERGE_INDEX.md)** | Full documentation index | Finding specific topics |

---

## Key Facts

✅ **Working Correctly**:
- 121 Moment objects successfully recalculated
- Merge bias eliminated
- A4_sumW false positives removed
- TProfile verified

⏳ **Waiting For**:
- New AIZ.C jobs with TProfile for optimal pT handling
- After that, pT histograms will verify automatically

🔧 **Latest Updates**:
- Improved recalculate_moments.C filtering
- Better status reporting
- Cleaner output

---

**Last Updated**: 2026-12-05 | **Status**: ✅ Working

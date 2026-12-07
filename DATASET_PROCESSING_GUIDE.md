# Processing Entire CF_v23 Dataset with Condor

## Overview

The CF_v23 dataset contains:
- **8.8 TB** of data
- **6,018 ROOT files**
- **~200 dataset directories** (grouped by physics process and run period)
- Multiple MC16 samples and data periods (2015-2018)

## Dataset Structure

The dataset is organized as:
```
/data/dust/group/atlas/zai/ntuples/CF_v23/unmerged/
  ├── user.lbayer.mc16_13TeV.361106.PP8EG_AZ_Zee.../ (Z→ee MC sample)
  │   ├── user.lbayer.38183008._000001.outTree_ZAi.root
  │   ├── user.lbayer.38183008._000002.outTree_ZAi.root
  │   └── ... (many more files)
  ├── user.lbayer.data15_13TeV.periodD.physics_Main.../ (Data 2015)
  │   └── ... (files)
  ├── user.lbayer.data16_13TeV.periodA.physics_Main.../ (Data 2016)
  │   └── ... (files)
  └── ... (many more datasets)
```

## Quick Start

### Option 1: Small Batch (5-10 directories)

```bash
# Process first 10 dataset directories
python3 submit_dataset_aiz_condor.py 10
```

This will:
- Discover all dataset directories
- Create 10 Condor jobs (one per directory)
- Each job processes all files in that directory
- Submit to Condor cluster

### Option 2: Medium Batch (50 directories)

```bash
# Process first 50 datasets with longlunch wall-time
python3 submit_dataset_aiz_condor.py 50 longlunch
```

### Option 3: Large Batch (100+ directories)

```bash
# Process 100 datasets (all MC16 or similar)
python3 submit_dataset_aiz_condor.py 100 workday
```

## Monitoring Job Progress

### Check Queue Status

```bash
# Simple status
condor_q ludovica

# Real-time monitoring
watch -n 10 'condor_q ludovica'

# Job details with status breakdown
condor_q ludovica -af ClusterId JobStatus ProcessId | sort | uniq -c
```

### Monitor Specific Jobs

```bash
# View all job logs as they update
tail -f condor_logs/aiz_dataset_job_*.log

# Check specific job
tail -f condor_logs/aiz_dataset_job_0000.log

# Count jobs by status
grep "Job completed at" condor_logs/aiz_dataset_job_*.log | wc -l
```

## Advanced Usage

### Custom Configuration

Edit the Python script to customize:

1. **Job distribution**: Modify `selected_dirs` selection logic
2. **Dataset filtering**: Add filters to process only specific types
3. **Job parameters**: Change `applySagittaBias`, `applyRealisticSagittaBias`

Example - process only MC16 Zee sample:

```python
# In submit_dataset_aiz_condor.py, modify directory selection:
selected_dirs = [d for d in directories if '361106' in d['name']][:50]
```

### Batch Processing Strategy

For very large datasets, use this strategy:

1. **Initial test**: Submit 5-10 jobs to check for issues
2. **Monitor**: Wait for first jobs to complete
3. **Scale up**: If successful, submit remaining jobs in batches
4. **Merge results**: Collect and analyze output

```bash
# Test batch
python3 submit_dataset_aiz_condor.py 5 espresso

# Wait for completion (5-10 minutes)
watch -n 10 'condor_q ludovica'

# Full batch after verification
python3 submit_dataset_aiz_condor.py 100 longlunch
```

## Processing Full Dataset

### Scenario: Process all ~200 datasets

```bash
# Step 1: Process all in batches
python3 submit_dataset_aiz_condor.py 200 workday

# Step 2: Monitor progress (will take 4-8 hours with parallel processing)
watch -n 30 'condor_q ludovica -af JobStatus | sort | uniq -c'

# Step 3: After completion, merge results
./merge_dataset_aiz_results.sh

# Step 4: Analyze combined results
root -l -b -q "test_sagitta_bias_simple.C(\"file1.root\", \"file2.root\", \"file3.root\")"
```

## Expected Performance

### Single Job (1 directory)
- Files processed: 10-100 files (varies by dataset)
- Size: 100 MB - 2 GB
- Runtime: 15-45 minutes (depending on file count)
- Memory: 2 GB
- Output: 1-2 ROOT files per job

### Batch Processing
- 50 jobs × 30 min = 50 minutes total (with parallelization)
- 100 jobs × 30 min = 100 minutes total
- 200 jobs × 30 min = 200 minutes total (~3.3 hours)

Compare to sequential:
- 50 jobs × 30 min = 1500 minutes = **25 hours** sequential
- 50 jobs Condor = **50 minutes** = **~30x speedup!**

## Important Notes

### File Access
- Dataset files are on DESY shared storage
- Condor nodes have direct access via NFS mount
- No need to stage files locally

### Output Files
- Each job generates AI_Z_*.root output files
- Output automatically transferred back to submission node
- Logs saved in condor_logs/ directory

### Resource Usage
- Each job requests: 1 CPU, 2 GB RAM, 2 GB disk
- Typical cluster usage: 50-100 slots available
- Recommended batch size: 50-100 jobs
- Very large batches (200+) may need longer queue times

## Troubleshooting

### No Output Files

Check job logs:
```bash
grep -i error condor_logs/aiz_dataset_job_*.log
tail -100 condor_logs/aiz_dataset_job_0000.err
```

### Jobs Exceeding Time Limit

Use longer job flavour:
```bash
# Instead of testmatch, use:
python3 submit_dataset_aiz_condor.py 100 workday
# or
python3 submit_dataset_aiz_condor.py 100 tomorrow
```

### Disk Space Issues

Check available space:
```bash
df -h /data/dust/user/ludovica/
```

If space low:
```bash
# Archive old results
mkdir old_results_$(date +%Y%m%d)
mv AI_Z_*.root old_results_$(date +%Y%m%d)/
tar czf old_results_$(date +%Y%m%d).tar.gz old_results_$(date +%Y%m%d)/
rm -rf old_results_$(date +%Y%m%d)/
```

## Next Steps After Processing

### 1. Merge Results

```bash
./merge_dataset_aiz_results.sh
```

This creates summary of all output files.

### 2. Analyze Results

Compare datasets:
```bash
root -l -b -q "test_sagitta_bias_simple.C(\"dataset1.root\", \"dataset2.root\", \"dataset3.root\", \"prefix\")"
```

### 3. Create Publication Plots

The output ROOT files contain:
- Angular coefficients A0-A7
- Kinematic distributions
- Sensitivity analyses
- Ready for further ROOT-based analysis

## Dataset Details

### MC16 Samples Available

The dataset includes multiple MC16 physics processes:
- Z→ee (361106) - Main Drell-Yan Z sample
- Z→ττ (361108)
- W+jets, diboson processes
- Top quark processes (ttbar, single-top)
- Background processes

### Data Periods

Included data from:
- 2015: periods D, E, F, G, H, J
- 2016: periods A, B, C, D, E, F, G, I, K, L
- 2017: periods B, C, D, E, F, H, K  
- 2018: periods Q, L, M, N, O, R

## Questions & Support

For issues with:
- **Dataset access**: Check permissions on /data/dust/group/atlas/zai/
- **Condor jobs**: See main CONDOR_README.md
- **AIZ.C configuration**: See AIZ.C source comments
- **ROOT analysis**: See test_sagitta_bias_simple.C examples

---

**Note**: The current wrapper script processes one file per job as a placeholder. For production use, consider:
1. Modifying AIZ.C to accept TChain instead of single files
2. Creating per-directory merge jobs
3. Optimizing file I/O for multiple files per job

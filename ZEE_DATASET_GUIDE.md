# Z→ee MC16 Dataset Processing - Quick Start

## Dataset Overview

**MC16 Z→ee (DID: 361106)**

```
Path: /data/dust/group/atlas/zai/ntuples/CF_v23/unmerged/
      user.lbayer.mc16_13TeV.361106.PP8EG_AZ_Zee.NTP_CF.e3601_s3126_r10201_p4239_v23_outTree_ZAi.root/

Files: 216
Size: 32 GB
Avg file: ~150 MB
Avg per job: ~4 GB
```

This is the **truth-level only** Z→ee production sample, perfect for angular analysis studies.

## Quick Start (2 minutes)

### 1. Submit Jobs

```bash
# 8 jobs - processes all 216 files in parallel
python3 submit_zee_aiz_condor.py 8

# or with longer wall-time for heavier processing
python3 submit_zee_aiz_condor.py 8 longlunch
```

### 2. Monitor Progress

```bash
# Check status
condor_q ludovica

# Real-time monitoring
watch -n 10 'condor_q ludovica'

# View logs as they run
tail -f condor_logs/aiz_zee_job_*.log
```

### 3. After Completion

```bash
# Check output files
ls -lh AI_Z_*.root

# Merge and analyze results
./merge_zee_aiz_results.sh

# Run comparison analysis
root -l -b -q "test_sagitta_bias_simple.C(\"file1.root\", \"file2.root\")"
```

## Expected Performance

**8 jobs × 25 files each = 216 files total**

- Sequential processing: 8-16 hours
- Parallel processing: 20-40 minutes
- **Speedup: 15-20x faster!** 🚀

**Job Timeline:**
- Queue wait: 5-15 min
- Execution: 20-40 min per job
- Total: ~40-60 min with parallelization

## File Naming Convention

Output files will be named: `AI_Z_Truth_sagittaBias_*.root`

Each job produces output with specific polynomial analysis:
- Job 0: polynomial A0
- Job 1: polynomial A1
- ...
- Job 7: polynomial A7
- Job 0 again: polynomial A0 (repeats if 8+ jobs)

## Command Reference

### Submit & Monitor
```bash
# Submit 8 jobs
python3 submit_zee_aiz_condor.py 8

# Check queue every 10 seconds
watch -n 10 'condor_q ludovica'

# View current job status
condor_q ludovica -af ClusterId JobStatus ProcessId

# Count completed jobs
grep "Job completed at" condor_logs/aiz_zee_job_*.log | wc -l
```

### Job Management
```bash
# Remove all your jobs
condor_rm ludovica

# Remove specific job
condor_rm <ClusterId>

# Check job details
condor_q ludovica -l <JobID>
```

### Logs & Debugging
```bash
# View all logs in real-time
tail -f condor_logs/aiz_zee_job_*.log

# Check specific job
tail -f condor_logs/aiz_zee_job_000.log

# Search for errors
grep -i error condor_logs/aiz_zee_job_*.log

# View full error output
cat condor_logs/aiz_zee_job_000.err
```

## Job Configurations

Each job runs AIZ.C with:
- **Input**: Z→ee MC16 (361106) dataset
- **Configuration**: truth-level (ifTrueOnly = true)
- **Sagitta bias**: fixed ±0.4% applied
- **Fiducial cuts**: none (full phase space)
- **Polynomial**: distributed A0-A7 across jobs

## Output Files

Each job generates:
```
AI_Z_Truth_sagittaBias_<config>_A<n>.root
```

Where:
- `<config>` = pT or Y binning
- `<n>` = polynomial index (0-7)

Each file contains:
- Angular coefficient distributions
- Kinematic distributions
- Sensitivity analyses
- Full histogram sets for A0-A7

## Analysis After Processing

### Merge Results
```bash
./merge_zee_aiz_results.sh
```

This creates a summary showing:
- All output files generated
- File sizes
- Polynomial coverage
- Next analysis steps

### Compare with Other Samples
```bash
# Compare with fixed bias
root -l -b -q "test_sagitta_bias_simple.C(\"AI_Z_Truth_Zai.root\", \"AI_Z_Truth_sagittaBias_Zai.root\", \"AI_Z_Truth_realisticSagitta_Zai.root\")"
```

### Create Publication Plots
```bash
# Run full analysis on output
root -l -b -q "test_sagitta_bias_simple.C(\"file1.root\", \"file2.root\", \"file3.root\", \"zee_analysis\")"
```

## Troubleshooting

### No Output Files
```bash
# Check if jobs ran
grep "Job completed at" condor_logs/aiz_zee_job_*.log | wc -l

# Check for errors
grep -i error condor_logs/aiz_zee_job_*.log

# View error log
cat condor_logs/aiz_zee_job_000.err
```

### Jobs Exceeding Time Limit
```bash
# Use longer wall-time
python3 submit_zee_aiz_condor.py 8 workday
```

### Disk Space Issues
```bash
# Check available space
df -h /data/dust/user/ludovica/

# Archive old results
mkdir zee_results_$(date +%Y%m%d)
mv AI_Z_*.root zee_results_$(date +%Y%m%d)/
```

## Advanced Usage

### Process Multiple Times with Different Biases

**Run 1: Fixed Bias**
```bash
# Edit run_aiz_zee_condor.sh:
# applySagittaBias = true;
# applyRealisticSagittaBias = false;

python3 submit_zee_aiz_condor.py 8
# Wait for completion...
mv AI_Z_*.root fixed_bias_results/
```

**Run 2: Realistic Bias**
```bash
# Edit run_aiz_zee_condor.sh:
# applySagittaBias = false;
# applyRealisticSagittaBias = true;

python3 submit_zee_aiz_condor.py 8
# Wait for completion...
mv AI_Z_*.root realistic_bias_results/
```

Then compare:
```bash
root -l -b -q "test_sagitta_bias_simple.C(\"no_bias.root\", \"fixed_bias_results/AI_Z_*.root\", \"realistic_bias_results/AI_Z_*.root\", \"zee_comparison\")"
```

### Custom Polynomial Index Focus

Edit `submit_zee_aiz_condor.py` to focus on specific polynomials:
```python
# Only process polynomial 4 (A4) - most sensitive to sagitta bias
poly_idx = 4  # Instead of: poly_idx = job_id % 8
```

## Dataset Details

### Sample Properties
- **Physics process**: Drell-Yan Z→ee production
- **MC generator**: Pythia 8 + EvtGen
- **PDF**: NNPDF 3.0
- **Truth level**: Yes (this is truth-only sample)
- **Filter efficiency**: 1.0 (full acceptance)

### Cross-section Information
- **LO cross-section**: 1901.1 pb
- **K-factor**: 1.026
- **Filter efficiency**: 1
- **Final xsec**: 1.95053 nb

### Production Details
- **Campaign**: mc16a, mc16d, mc16e (combined)
- **Pileup profile**: 2015-2017 data
- **Reconstruction**: Not included (truth-level only)
- **Ntuples**: 216 files prepared

## Related Documents

- **CONDOR_README.md** - General Condor system documentation
- **CONDOR_QUICKREF.sh** - Quick reference for all commands
- **test_sagitta_bias_simple.C** - Analysis macro for results

## Support

For issues:
- **Dataset access**: Check permissions on shared storage
- **Condor problems**: DESY Computing Support
- **AIZ.C questions**: See source code comments

---

**Ready to process Z→ee! Start with:**
```bash
python3 submit_zee_aiz_condor.py 8
```

**Expected completion: ~40-60 minutes** ⏱️

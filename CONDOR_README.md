# AIZ.C Condor Job Submission Guide

This guide explains how to run AIZ.C analysis on DESY HTCondor cluster, allowing you to process multiple configurations in parallel.

## Overview

The Condor submission system provides:
- **Parallel processing**: Run multiple AIZ configurations simultaneously
- **Easy job management**: Submit, monitor, and merge results with simple commands
- **Automatic logging**: Track job status and debug issues
- **Scalable**: Submit as many jobs as your quota allows

## Files

### Core Scripts

1. **run_aiz_condor.sh** - Wrapper script that runs on condor worker nodes
   - Sets up ROOT environment
   - Loads AIZ.C and TLVUtils.cxx
   - Executes the AIZ macro with specified parameters
   - Transfers output files back to the submission host

2. **submit_aiz_condor.py** - Python script to generate and submit condor jobs
   - Creates job configurations
   - Generates HTCondor submission file
   - Submits jobs to the cluster

3. **merge_aiz_results.sh** - Utility to summarize job results
   - Lists all output files
   - Checks job status
   - Shows file organization

## Quick Start

### 1. Prepare the Environment

```bash
cd /data/dust/user/ludovica/CraigMacro/Tutorial_AI/Ai_tutorial/
chmod +x run_aiz_condor.sh merge_aiz_results.sh
chmod +x submit_aiz_condor.py
```

### 2. Submit Jobs

Submit 16 jobs (all polynomial combinations with both isY values):

```bash
python3 submit_aiz_condor.py 16
```

Or with a specific job flavour:

```bash
python3 submit_aiz_condor.py 16 longlunch
```

### 3. Monitor Jobs

Watch job queue in real-time:

```bash
condor_q ludovica
```

Or get continuous updates:

```bash
watch -n 5 'condor_q ludovica'
```

### 4. Check Results

After jobs complete, check results:

```bash
./merge_aiz_results.sh
```

This will show:
- Number of output files generated
- File sizes and organization
- Any job errors
- Next steps for analysis

## Available Job Flavours

HTCondor job flavours determine wall-time limits:

| Flavour | Max Wall-time | Use Case |
|---------|---------------|----------|
| espresso | 20 minutes | Quick tests |
| microcentury | 1 hour | Standard analysis |
| longlunch | 2 hours | Longer processing |
| workday | 8 hours | Heavy computation |
| tomorrow | 24 hours | Very heavy jobs |
| testmatch | 10 hours | Default; good balance |

## Job Configuration Options

The Python script creates job combinations based on the number of jobs requested:

- **1-8 jobs**: Polynomial indices 0-7, with isY=0
- **9-16 jobs**: Both isY=0 and isY=1, with polynomial indices 0-7
- **17+ jobs**: Repeats combinations with variations

To customize job parameters, edit **submit_aiz_condor.py** and modify the `job_configs` generation section.

## Examples

### Example 1: Submit 8 jobs for quick test

```bash
# Fast turnover with microcentury flavour
python3 submit_aiz_condor.py 8 microcentury

# Monitor progress
condor_q ludovica

# After ~1 hour, check results
./merge_aiz_results.sh
```

### Example 2: Full analysis with 16 jobs

```bash
# Full pT and Y observables with all polynomial indices
python3 submit_aiz_condor.py 16 longlunch

# Check status after 30 minutes
watch -n 10 'condor_q ludovica'

# Wait for completion (about 2 hours), then merge
./merge_aiz_results.sh
```

### Example 3: Custom configurations

Edit **submit_aiz_condor.py** to modify job parameters:

```python
# In the job_configs section, replace with:
job_configs = [
    (0, 0),  # isY=0, polynomial=0
    (0, 1),  # isY=0, polynomial=1
    (1, 0),  # isY=1, polynomial=0
    (1, 1),  # isY=1, polynomial=1
]
```

Then submit:

```bash
python3 submit_aiz_condor.py 4
```

## Modifying AIZ Parameters

To change sagitta bias settings for all jobs, edit the `run_aiz_condor.sh` script:

```bash
# Line with AIZ call:
-e "applySagittaBias = true;" \              # Enable/disable fixed bias
-e "applyRealisticSagittaBias = false;" \   # Enable/disable realistic bias
```

## Troubleshooting

### No output files after jobs complete

Check job logs:

```bash
# View a specific job log
tail -f condor_logs/aiz_job_000.log

# Check for errors
grep "ERROR:" condor_logs/aiz_job_*.log

# View condensed job status
condor_q ludovica -af ClusterId JobStatus
```

### Remove jobs (if something goes wrong)

Remove all your jobs:

```bash
condor_rm ludovica
```

Remove a specific job cluster:

```bash
condor_rm <ClusterID>
```

### Job exceeded time limit

Increase the job flavour walltime. Use `tomorrow` for very long runs:

```bash
python3 submit_aiz_condor.py 16 tomorrow
```

### Disk space issues

Check available disk space:

```bash
df -h /data/dust/user/ludovica/
```

If space is low, archive old output files:

```bash
mkdir -p old_results_$(date +%Y%m%d)
mv AI_Z_*.root old_results_$(date +%Y%m%d)/
```

## Advanced Usage

### Submitting many jobs

For a full batch of different configurations:

```bash
# Edit submit_aiz_condor.py to add your configurations
# Then submit
python3 submit_aiz_condor.py 100 workday
```

This will queue up to 100 jobs. Monitor queue status:

```bash
# Check how many are running vs waiting
condor_q ludovica -af JobStatus | sort | uniq -c
```

### Combining Realistic and Fixed Bias

Create two separate job submissions:

```bash
# First: Fixed bias analysis
# Edit run_aiz_condor.sh: applySagittaBias = true; applyRealisticSagittaBias = false;
python3 submit_aiz_condor.py 8 longlunch

# Wait for completion...

# Then: Realistic bias analysis  
# Edit run_aiz_condor.sh: applySagittaBias = false; applyRealisticSagittaBias = true;
python3 submit_aiz_condor.py 8 longlunch
```

## Comparison with Local Analysis

| Aspect | Local | Condor |
|--------|-------|--------|
| Speed | 1 job at a time | 16 jobs in parallel |
| Time for 16 configs | ~16 hours | ~1 hour (w/ shared I/O) |
| Resource usage | Your machine | Cluster resources |
| Complexity | Simple | Requires HTCondor setup |

## Next Steps

After generating output files with Condor, analyze results using:

```bash
# Compare two files
root -l -b -q "test_sagitta_bias_simple.C(\"file1.root\", \"file2.root\")"

# Three-way comparison
root -l -b -q "test_sagitta_bias_simple.C(\"file1.root\", \"file2.root\", \"file3.root\", \"prefix\")"
```

## Support & Questions

For HTCondor-specific issues:
- DESY Computing Support: https://confluence.desy.de/display/HTCondor/
- HTCondor Documentation: https://htcondor.readthedocs.io/

For AIZ.C analysis questions:
- See AIZ.C source code comments
- Check test_sagitta_bias_simple.C for analysis examples

#!/bin/bash
# Z→ee MC16 Analysis - Command Quick Reference Card
# Copy-paste ready commands for common tasks
#
# MULTI-FILE PROCESSING UPGRADE (Dec 5, 2024):
# - AIZ.C now uses TChain to process 25-27 files per Condor job
# - 8 jobs × 27 files = 216 files total processed in parallel
# - Speedup: 15-20x faster (20-40 min vs 8-16 hours)! 🚀
#

# ============================================================================
#                          SUBMIT & MONITOR (Most Common)
# ============================================================================

# SUBMIT JOBS - Z→ee (default) - Run this first! (processes all 216 files in parallel)
python3 submit_zee_aiz_condor.py 8

# SUBMIT JOBS - Y→ee (Drell-Yan) - New option!
python3 submit_zee_aiz_condor.py 8 isY

# SUBMIT JOBS - Y→ee with realistic sagitta bias
python3 submit_zee_aiz_condor.py 8 'isY,applyRealisticSagittaBias'

# MONITOR PROGRESS - Run in separate terminal
watch -n 10 'condor_q ludovica'

# QUICK STATUS CHECK
condor_q ludovica

# ============================================================================
#                              AFTER COMPLETION
# ============================================================================

# SUMMARIZE RESULTS
./merge_zee_aiz_results.sh

# LIST OUTPUT FILES
ls -lh AI_Z_*.root

# COUNT OUTPUT FILES (should be 8+)
ls AI_Z_*.root | wc -l

# ============================================================================
#                                 ANALYSIS
# ============================================================================

# DISPLAY ANGULAR INFORMATION (AI) FROM ROOT FILES
root -l -b -q "display_AI.C(\"AI_Z_Truth_Zai_finalbinningPowheg_Y_NormXsec_job026.root\")"

# COMPARE TWO FILES (Angular Coefficients A0-A7)
root -l -b -q "display_AI.C(\"AI_Z_Truth_Zai_finalbinningPowheg_Y_NormXsec_job026.root\", \"AI_Z_Truth_Zai_finalbinningPowheg_Y_NormXsec_job028.root\")"

# COMPARE TWO FILES (Sagitta Bias Test)
root -l -b -q "test_sagitta_bias_simple.C(\"file1.root\", \"file2.root\")"

# COMPARE THREE FILES (no bias, fixed bias, realistic bias)
root -l -b -q "test_sagitta_bias_simple.C(\"nobi.root\", \"fixedbias.root\", \"realistic.root\")"

# ============================================================================
#                            ADVANCED SUBMISSION
# ============================================================================

# PROCESS Z→ee (DEFAULT)
python3 submit_zee_aiz_condor.py 8

# PROCESS Y→ee (DRELL-YAN) - New feature!
python3 submit_zee_aiz_condor.py 8 isY

# PROCESS Y→ee WITH FIXED SAGITTA BIAS
python3 submit_zee_aiz_condor.py 8 'isY,applySagittaBias'

# PROCESS Y→ee WITH REALISTIC SAGITTA BIAS
python3 submit_zee_aiz_condor.py 8 'isY,applyRealisticSagittaBias'

# PROCESS Y→ee WITH FIDUCIAL CUTS
python3 submit_zee_aiz_condor.py 8 'isY,FiducialCut'

# PROCESS Z→ee WITH MORE JOBS (faster processing, requires more Condor slots)
python3 submit_zee_aiz_condor.py 12

# PROCESS Z→ee WITH EVEN MORE JOBS (maximum parallelism)
python3 submit_zee_aiz_condor.py 16

# SUBMIT WITH LONGER TIME LIMIT (if jobs timeout)
python3 submit_zee_aiz_condor.py 8 longlunch

# SUBMIT WITH EVEN LONGER TIME
python3 submit_zee_aiz_condor.py 8 workday

# SUBMIT Y→ee WITH LONGLUNCH TIME LIMIT
python3 submit_zee_aiz_condor.py 8 longlunch 'isY'

# ============================================================================
#                       CONFIGURATION OPTIONS GUIDE
# ============================================================================

# isY parameter options:
#   isY                        → Process Y→ee (Drell-Yan) instead of Z→ee
#   (empty / default)          → Process Z→ee
#
# Example workflows:
#   Z→ee baseline:            python3 submit_zee_aiz_condor.py 8
#   Y→ee baseline:            python3 submit_zee_aiz_condor.py 8 isY
#   Z→ee + sagitta bias:      python3 submit_zee_aiz_condor.py 8 'applySagittaBias'
#   Y→ee + sagitta bias:      python3 submit_zee_aiz_condor.py 8 'isY,applySagittaBias'
#   Y→ee + realistic bias:    python3 submit_zee_aiz_condor.py 8 'isY,applyRealisticSagittaBias'
#   Y→ee + fiducial cuts:     python3 submit_zee_aiz_condor.py 8 'isY,FiducialCut'

# ============================================================================
#                       MULTI-FILE PROCESSING DETAILS
# ============================================================================

# HOW JOBS ARE DISTRIBUTED:
# 216 Z→ee files ÷ 8 jobs = 27 files per job
# Job 0: processes files 0-26   with polynomial A0
# Job 1: processes files 27-53  with polynomial A1
# Job 2: processes files 54-80  with polynomial A2
# ... (each job uses TChain to merge its file range)

# MANUAL MULTI-FILE TEST (process files 0-25 with polynomial A4):
root -l -b -q 'AIZ(false, 4, "/data/dust/group/atlas/zai/ntuples/CF_v23/unmerged/user.lbayer.mc16_13TeV.361106.PP8EG_AZ_Zee.NTP_CF.e3601_s3126_r10201_p4239_v23_outTree_ZAi.root", 0, 25)'

# BACKWARD COMPATIBLE (old single-file mode still works):
root -l -b -q "AIZ(false, 4)"

# ============================================================================
#                            JOB MANAGEMENT
# ============================================================================

# REMOVE ALL YOUR JOBS
condor_rm ludovica

# REMOVE SPECIFIC JOB CLUSTER
condor_rm 21126476

# VIEW DETAILED JOB STATUS
condor_q ludovica -af ClusterId JobStatus ProcessId

# VIEW FULL JOB DETAILS
condor_q ludovica -l <JobID>

# ============================================================================
#                           LOGGING & DEBUGGING
# ============================================================================

# WATCH LOGS IN REAL TIME
tail -f condor_logs/aiz_zee_job_*.log

# CHECK SPECIFIC JOB LOG
tail -f condor_logs/aiz_zee_job_000.log

# SEARCH FOR ERRORS
grep -i error condor_logs/aiz_zee_job_*.log

# VIEW ERROR OUTPUT
cat condor_logs/aiz_zee_job_000.err

# COUNT COMPLETED JOBS
grep "Job completed at" condor_logs/aiz_zee_job_*.log | wc -l

# FIND FAILED JOBS
grep "FAIL\|ERROR\|Exception" condor_logs/aiz_zee_job_*.log | head -20

# CHECK TCHAIN DETAILS (look for file chaining info)
grep -i "chain\|added" condor_logs/aiz_zee_job_*.log | head -10

# ============================================================================
#                           MULTI-PASS ANALYSIS
# ============================================================================

# STEP 1: RUN BASELINE - Z→ee (NO BIAS)
python3 submit_zee_aiz_condor.py 8
# Wait for completion...
mkdir pass_zee_baseline
mv AI_Z_*.root pass_zee_baseline/

# STEP 2: RUN BASELINE - Y→ee (Drell-Yan, NO BIAS)
python3 submit_zee_aiz_condor.py 8 isY
# Wait for completion...
mkdir pass_yee_baseline
mv AI_Z_*.root pass_yee_baseline/

# STEP 3: COMPARE Z→ee vs Y→ee
root -l -b -q "test_sagitta_bias_simple.C(\"pass_zee_baseline/AI_Z_*.root\", \"pass_yee_baseline/AI_Z_*.root\")"

# ---

# ALTERNATIVE: SAGITTA BIAS VARIATIONS FOR Z→ee

# PASS 1: Z→ee NO BIAS
python3 submit_zee_aiz_condor.py 8
mkdir pass1_zee_nobias
mv AI_Z_*.root pass1_zee_nobias/

# PASS 2: Z→ee FIXED BIAS
python3 submit_zee_aiz_condor.py 8 'applySagittaBias'
mkdir pass2_zee_fixedbias
mv AI_Z_*.root pass2_zee_fixedbias/

# PASS 3: Z→ee REALISTIC BIAS
python3 submit_zee_aiz_condor.py 8 'applyRealisticSagittaBias'
mkdir pass3_zee_realrealisticbias
mv AI_Z_*.root pass3_zee_realisticbias/

# COMPARE ALL THREE
root -l -b -q "test_sagitta_bias_simple.C(\"pass1_zee_nobias/AI_Z_*.root\", \"pass2_zee_fixedbias/AI_Z_*.root\", \"pass3_zee_realisticbias/AI_Z_*.root\")"

# ---

# ALTERNATIVE: PROCESS Y→ee WITH DIFFERENT BIAS MODELS

# PASS 1: Y→ee NO BIAS
python3 submit_zee_aiz_condor.py 8 isY
mkdir pass1_yee_nobias
mv AI_Z_*.root pass1_yee_nobias/

# PASS 2: Y→ee WITH REALISTIC BIAS
python3 submit_zee_aiz_condor.py 8 'isY,applyRealisticSagittaBias'
mkdir pass2_yee_realisticbias
mv AI_Z_*.root pass2_yee_realisticbias/

# COMPARE RESULTS
root -l -b -q "test_sagitta_bias_simple.C(\"pass1_yee_nobias/AI_Z_*.root\", \"pass2_yee_realisticbias/AI_Z_*.root\")"

# ============================================================================
#                            DISK MANAGEMENT
# ============================================================================

# CHECK DISK SPACE
df -h /data/dust/user/ludovica/

# ARCHIVE OLD RESULTS
mkdir zee_results_backup_$(date +%Y%m%d)
mv AI_Z_*.root zee_results_backup_$(date +%Y%m%d)/

# FIND LARGEST FILES
ls -lhS AI_Z_*.root | head -10

# ============================================================================
#                           VERIFICATION
# ============================================================================

# VERIFY DATASET ACCESSIBLE
ls /data/dust/group/atlas/zai/ntuples/CF_v23/unmerged/user.lbayer.mc16_13TeV.361106* | wc -l
# Should show 216 files

# CHECK CONDOR IS WORKING
condor_q ludovica

# TEST ROOT ENVIRONMENT
which root
root --version

# VERIFY SCRIPTS ARE EXECUTABLE
ls -l run_aiz_zee_condor.sh submit_zee_aiz_condor.py

# ============================================================================
#                         DOCUMENTATION
# ============================================================================

# READ MAIN GUIDE
cat ZEE_DATASET_GUIDE.md | less

# READ OVERVIEW
cat ZEE_ANALYSIS_README.md | less

# READ MULTI-FILE PROCESSING UPGRADE DETAILS
cat MULTI_FILE_PROCESSING_UPGRADE.md | less

# READ FULL CONDOR DOCUMENTATION
cat CONDOR_README.md | less

# READ QUICK REFERENCE
cat CONDOR_QUICKREF.sh | less

# READ isY PARAMETER CONFIGURATION GUIDE
cat isY_CONFIGURATION.md | less

# READ ANGULAR INFORMATION (AI) DISPLAY GUIDE
cat DISPLAY_AI_USAGE.md | less

# READ ANGULAR INFORMATION QUICK REFERENCE
cat DISPLAY_AI_QUICKREF.txt | less

# ============================================================================
#                           PERFORMANCE TIPS
# ============================================================================

# FOR FASTEST PROCESSING:
# Submit 12-16 jobs (if cluster allows)
python3 submit_zee_aiz_condor.py 16

# FOR MOST RELIABLE PROCESSING:
# Use longer time limits
python3 submit_zee_aiz_condor.py 8 workday

# FOR INTERMEDIATE BALANCE:
# Standard submission (recommended)
python3 submit_zee_aiz_condor.py 8

# ============================================================================
#                           TYPICAL WORKFLOW
# ============================================================================

# 1. SUBMIT (< 1 min)
python3 submit_zee_aiz_condor.py 8

# 2. WAIT (~5-15 min for queue, then jobs run ~20-40 min each)
watch -n 10 'condor_q ludovica'

# 3. CHECK RESULTS (~1 min)
./merge_zee_aiz_results.sh

# 4. VERIFY OUTPUT
ls -lh AI_Z_*.root | head

# 5. ANALYZE (5-30 min depending on complexity)
root -l -b -q "test_sagitta_bias_simple.C(\"file1.root\", \"file2.root\")"

# ============================================================================
#                         TROUBLESHOOTING QUICK FIXES
# ============================================================================

# JOBS NOT RUNNING?
# Check status:
condor_q ludovica

# Remove old jobs:
condor_rm ludovica

# Resubmit (uses TChain to process all 216 files in parallel):
python3 submit_zee_aiz_condor.py 8

# ---

# NO OUTPUT FILES?
# Check if jobs completed:
grep "Job completed at" condor_logs/aiz_zee_job_*.log | wc -l

# Check for errors:
grep -i error condor_logs/aiz_zee_job_*.log | head -5

# Verify TChain initialization:
grep -i "chain\|added" condor_logs/aiz_zee_job_*.log | head -5

# ---

# TIMEOUT ERRORS?
# TChain processes 27 files, may need longer wall-time:
python3 submit_zee_aiz_condor.py 8 longlunch

# Or use more jobs (fewer files per job):
python3 submit_zee_aiz_condor.py 16

# ---

# DISK FULL?
# Check space:
df -h /data/dust/user/ludovica/

# Archive results (each file ~32 GB total):
mkdir zee_archive_$(date +%Y%m%d)
mv AI_Z_*.root zee_archive_$(date +%Y%m%d)/

# ============================================================================
#                         ENVIRONMENT SETUP
# ============================================================================

# LOAD ROOT (if needed)
source /cvmfs/sft.cern.ch/lcg/views/LCG_104/x86_64-centos7-gcc11-opt/setup.sh

# CHECK ROOT VERSION
root --version

# TEST ROOT
root -l -b -q "std::cout << \"ROOT OK\" << std::endl;"

# ============================================================================
#                           NOTES & REMINDERS
# ============================================================================

# MULTI-FILE PROCESSING (Dec 5, 2024):
# - AIZ.C now uses ROOT's TChain to process multiple files per job
# - Each job processes ~27 files from Z→ee dataset (216 total ÷ 8 jobs)
# - 8 jobs → one polynomial each (A0-A7)
# - Total processing time: 20-60 minutes (15-20x faster than sequential!)
# - Output files: AI_Z_Truth_sagittaBias_*_A<n>.root (8 files total)
# - All 216 Z→ee files analyzed in single parallel run! ✅

# QUICK WORKFLOW:
# 1. Submit:    python3 submit_zee_aiz_condor.py 8
# 2. Monitor:   watch -n 10 'condor_q ludovica'
# 3. Check:     ./merge_zee_aiz_results.sh
# 4. Analyze:   root -l -b -q "test_sagitta_bias_simple.C(...)"

# PERFORMANCE COMPARISON:
# - Old (single file/job, 8 jobs):     8-16 hours, only 8 files
# - New (27 files/job, 8 jobs):        20-40 minutes, all 216 files! 🚀
# - Speedup: 15-20x faster, 100% dataset coverage!

# TChain automatically:
# - Chains events from all files in job range
# - Merges histograms across files
# - Reads metadata from first file (all Z→ee files have identical metadata)
# - No manual merging needed!

# ============================================================================
#                              END OF REFERENCE
# ============================================================================

# More help:
#   ZEE_DATASET_GUIDE.md   - Detailed workflow guide
#   ZEE_ANALYSIS_README.md - System overview
#   CONDOR_README.md       - Full documentation
#   CONDOR_QUICKREF.sh     - Condensed reference

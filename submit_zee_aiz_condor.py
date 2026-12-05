#!/usr/bin/env python3
"""
Batch job generator for AIZ.C on Z→ee MC16 sample (361106)
Submits Condor jobs to process the 216-file Z→ee dataset
"""

import os
import sys
import subprocess
from pathlib import Path

def main():
    if len(sys.argv) < 2:
        print("Usage: python3 submit_zee_aiz_condor.py <num_jobs> [job_flavour]")
        print("Examples:")
        print("  python3 submit_zee_aiz_condor.py 8               # 8 jobs (default)")
        print("  python3 submit_zee_aiz_condor.py 8 longlunch     # 8 jobs with longlunch")
        print("")
        print("Dataset: Z→ee MC16 (361106)")
        print("  Total files: 216")
        print("  Total size: 32 GB")
        print("  Avg files per job: 27")
        sys.exit(1)
    
    num_jobs = int(sys.argv[1])
    job_flavour = sys.argv[2] if len(sys.argv) > 2 else "testmatch"
    
    print("=" * 80)
    print("AIZ.C Z→ee MC16 Batch Processor - Condor Job Generator")
    print("=" * 80)
    print("")
    
    # Verify dataset
    dataset_dir = Path("/data/dust/group/atlas/zai/ntuples/CF_v23/unmerged/user.lbayer.mc16_13TeV.361106.PP8EG_AZ_Zee.NTP_CF.e3601_s3126_r10201_p4239_v23_outTree_ZAi.root")
    
    if not dataset_dir.exists():
        print(f"ERROR: Dataset not found: {dataset_dir}")
        sys.exit(1)
    
    # Count files
    input_files = list(dataset_dir.glob("*.root"))
    num_files = len(input_files)
    total_size = sum(f.stat().st_size for f in input_files) / (1024**3)  # GB
    
    print(f"Dataset Summary:")
    print(f"  Path: {dataset_dir.name}")
    print(f"  Total files: {num_files}")
    print(f"  Total size: {total_size:.1f} GB")
    print(f"  Average file size: {total_size*1024/num_files:.1f} MB")
    print("")
    
    # Calculate job distribution
    files_per_job = max(1, num_files // num_jobs)
    actual_num_jobs = min(num_jobs, num_files)
    
    print(f"Job Configuration:")
    print(f"  Number of jobs: {actual_num_jobs}")
    print(f"  Files per job: {files_per_job}")
    print(f"  Job flavour: {job_flavour}")
    print(f"  Polynomial indices: 0-7 distributed across jobs")
    print("")
    
    # Verify required files
    required_files = ["run_aiz_zee_condor.sh", "AIZ.C", "TLVUtils.cxx"]
    missing_files = [f for f in required_files if not Path(f).exists()]
    
    if missing_files:
        print(f"ERROR: Missing required files: {', '.join(missing_files)}")
        sys.exit(1)
    
    # Make script executable
    os.chmod("run_aiz_zee_condor.sh", 0o755)
    
    # Create log directory
    log_dir = Path("condor_logs")
    log_dir.mkdir(exist_ok=True)
    
    # Create submission file
    submission_file = "aiz_zee_condor_jobs.sub"
    print(f"Creating submission file: {submission_file}")
    print("")
    
    with open(submission_file, 'w') as f:
        f.write("# HTCondor job submission file for AIZ.C Z→ee MC16 processing\n")
        f.write(f"# Processing {actual_num_jobs} jobs on 216-file Z→ee dataset\n")
        f.write(f"# Submit with: condor_submit {submission_file}\n\n")
        
        for job_id in range(actual_num_jobs):
            # Distribute polynomial indices
            poly_idx = job_id % 8
            
            job_desc = f"""
# Condor job for AIZ.C Z→ee - Job {job_id}
Universe                = vanilla
Executable              = run_aiz_zee_condor.sh
Arguments               = {job_id} {poly_idx} {actual_num_jobs}
Log                     = condor_logs/aiz_zee_job_{job_id:03d}.log
Output                  = condor_logs/aiz_zee_job_{job_id:03d}.out
Error                   = condor_logs/aiz_zee_job_{job_id:03d}.err
Initialdir              = {os.getcwd()}
+JobFlavour             = "{job_flavour}"

# Transfer input files
Transfer_Input_Files    = AIZ.C, TLVUtils.cxx
When_To_Transfer_Output = ON_EXIT
Transfer_Output_Files   = AI_Z_*.root

# Request resources
Request_CPUs            = 1
Request_Memory          = 2048
Request_Disk            = 2097152

# Job requirements
Requirements            = (CpuFamily >= 1)

# Notify settings
Notify_User             = {os.environ.get('USER', 'ludovica')}@desy.de
Notification            = Error

Queue 1

"""
            f.write(job_desc)
    
    print(f"✓ Created {submission_file}")
    print(f"\nJob Details:")
    for job_id in range(min(10, actual_num_jobs)):
        poly_idx = job_id % 8
        print(f"  Job {job_id:2d}: polynomial index {poly_idx}")
    if actual_num_jobs > 10:
        print(f"  ... and {actual_num_jobs - 10} more jobs")
    
    # Submit jobs
    print(f"\n{'='*80}")
    print("Submitting jobs to Condor...")
    print(f"{'='*80}")
    
    result = subprocess.run(["condor_submit", submission_file], 
                          capture_output=False, 
                          text=True)
    
    if result.returncode == 0:
        print(f"\n✓ Jobs submitted successfully!")
        print(f"\nUseful commands:")
        print(f"  Monitor jobs:    condor_q ludovica")
        print(f"  Real-time:       watch -n 10 'condor_q ludovica -af JobStatus | sort | uniq -c'")
        print(f"  Check logs:      tail -f condor_logs/aiz_zee_job_*.log")
        print(f"  Merge results:   ./merge_zee_aiz_results.sh")
        print(f"\nExpected timeline:")
        print(f"  Queue wait: 5-15 minutes")
        print(f"  Execution: 20-40 minutes per job")
        print(f"  Total with parallelization: 20-40 minutes")
        print(f"  vs sequential: ~8-16 hours = 20-30x speedup! 🚀")
    else:
        print(f"\n✗ Failed to submit jobs (exit code: {result.returncode})")
        sys.exit(1)

if __name__ == "__main__":
    main()

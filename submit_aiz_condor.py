#!/usr/bin/env python3
"""
Condor job submission script for AIZ.C analysis
Submits jobs to run AIZ macro with different configurations

Usage:
    python3 submit_aiz_condor.py <num_jobs> [job_flavour]
    
Examples:
    python3 submit_aiz_condor.py 16                    # 16 jobs with default flavour
    python3 submit_aiz_condor.py 8 longlunch           # 8 jobs with longlunch flavour
"""

import sys
import os
import subprocess
from pathlib import Path

def create_condor_job(isY, polynomial_index, job_id, job_flavour="testmatch"):
    """Create a single condor job description"""
    
    job_desc = f"""
# Condor job for AIZ.C - isY={isY}, polynomial={polynomial_index}
Universe                = vanilla
Executable              = run_aiz_condor.sh
Arguments               = {isY} {polynomial_index}
Log                     = condor_logs/aiz_job_{job_id:03d}.log
Output                  = condor_logs/aiz_job_{job_id:03d}.out
Error                   = condor_logs/aiz_job_{job_id:03d}.err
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
    return job_desc

def main():
    if len(sys.argv) < 2:
        print("Usage: python3 submit_aiz_condor.py <num_jobs> [job_flavour]")
        print("Examples:")
        print("  python3 submit_aiz_condor.py 16                    # Default: testmatch")
        print("  python3 submit_aiz_condor.py 8 longlunch           # With longlunch flavour")
        print("\nAvailable job flavours: espresso, microcentury, longlunch, workday, tomorrow, testmatch")
        sys.exit(1)
    
    num_jobs = int(sys.argv[1])
    job_flavour = sys.argv[2] if len(sys.argv) > 2 else "testmatch"
    
    print(f"=== AIZ Condor Job Submission ===")
    print(f"Number of jobs: {num_jobs}")
    print(f"Job flavour: {job_flavour}")
    print(f"Working directory: {os.getcwd()}")
    
    # Verify required files exist
    required_files = ["run_aiz_condor.sh", "AIZ.C", "TLVUtils.cxx"]
    for file in required_files:
        if not Path(file).exists():
            print(f"ERROR: Required file not found: {file}")
            sys.exit(1)
    
    # Make script executable
    os.chmod("run_aiz_condor.sh", 0o755)
    
    # Create log directory
    log_dir = Path("condor_logs")
    log_dir.mkdir(exist_ok=True)
    print(f"Log directory: {log_dir}")
    
    # Generate job configurations
    # We'll create combinations of isY (0,1) and polynomial indices (0-7)
    # This gives us 16 unique combinations
    job_configs = []
    
    # Decide how to distribute jobs
    if num_jobs <= 8:
        # Just vary polynomial index with isY=0
        for i in range(num_jobs):
            isY = 0
            polynomial_index = i % 8
            job_configs.append((isY, polynomial_index))
    elif num_jobs <= 16:
        # Vary polynomial index (0-7) with isY in {0,1}
        for i in range(num_jobs):
            isY = i // 8
            polynomial_index = i % 8
            job_configs.append((isY, polynomial_index))
    else:
        # For more jobs, repeat the combinations
        for i in range(num_jobs):
            isY = (i // 8) % 2
            polynomial_index = i % 8
            job_configs.append((isY, polynomial_index))
    
    # Create submission file
    submission_file = "aiz_condor_jobs.sub"
    print(f"\nCreating submission file: {submission_file}")
    
    with open(submission_file, 'w') as f:
        f.write("# HTCondor job submission file for AIZ.C analysis\n")
        f.write(f"# Generated for {num_jobs} jobs\n")
        f.write(f"# Submit with: condor_submit {submission_file}\n\n")
        
        for job_id, (isY, poly_idx) in enumerate(job_configs):
            job_desc = create_condor_job(isY, poly_idx, job_id, job_flavour)
            f.write(job_desc)
    
    print(f"✓ Created {submission_file}")
    print(f"\nJob configurations ({num_jobs} total):")
    for job_id, (isY, poly_idx) in enumerate(job_configs):
        print(f"  Job {job_id:2d}: isY={isY}, polynomial={poly_idx}")
    
    # Submit jobs
    print(f"\n{'='*50}")
    print("Submitting jobs to Condor...")
    print(f"{'='*50}")
    
    result = subprocess.run(["condor_submit", submission_file], 
                          capture_output=False, 
                          text=True)
    
    if result.returncode == 0:
        print(f"\n✓ Jobs submitted successfully!")
        print(f"\nUseful commands:")
        print(f"  Monitor jobs:    condor_q")
        print(f"  Job details:     condor_q -l")
        print(f"  Specific user:   condor_q {os.environ.get('USER', 'ludovica')}")
        print(f"  Job status:      condor_status")
        print(f"  Remove all jobs: condor_rm {os.environ.get('USER', 'ludovica')}")
        print(f"  Check logs:      tail -f condor_logs/aiz_job_*.log")
    else:
        print(f"\n✗ Failed to submit jobs (exit code: {result.returncode})")
        sys.exit(1)

if __name__ == "__main__":
    main()

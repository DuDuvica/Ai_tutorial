#!/usr/bin/env python3
"""
Batch job generator for AIZ.C on entire CF_v23 dataset
Creates Condor jobs to process directories from /data/dust/group/atlas/zai/ntuples/CF_v23/unmerged/
"""

import os
import sys
import subprocess
from pathlib import Path
from collections import defaultdict

def discover_dataset_directories():
    """Discover all input directories in the CF_v23 dataset"""
    base_path = Path("/data/dust/group/atlas/zai/ntuples/CF_v23/unmerged")
    
    if not base_path.exists():
        print(f"ERROR: Dataset path not found: {base_path}")
        return None
    
    # Find all directories containing .root files
    directories = []
    
    for item in sorted(base_path.iterdir()):
        if item.is_dir() and item.name.startswith("user.lbayer"):
            root_files = list(item.glob("*.root"))
            if root_files:
                directories.append({
                    'name': item.name,
                    'path': str(item),
                    'num_files': len(root_files),
                    'size_mb': sum(f.stat().st_size for f in root_files) // (1024*1024)
                })
    
    return directories

def create_condor_job(dir_info, job_id, job_flavour="testmatch"):
    """Create a single condor job for a directory"""
    
    # Escape the path properly for condor
    escaped_path = dir_info['path'].replace('"', '\\"')
    
    job_desc = f"""
# Condor job for AIZ.C - Directory {job_id}
Universe                = vanilla
Executable              = run_aiz_dataset_job.sh
Arguments               = {job_id} {dir_info['path']} {dir_info['name']}
Log                     = condor_logs/aiz_dataset_job_{job_id:04d}.log
Output                  = condor_logs/aiz_dataset_job_{job_id:04d}.out
Error                   = condor_logs/aiz_dataset_job_{job_id:04d}.err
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
        print("Usage: python3 submit_dataset_aiz_condor.py <max_jobs> [job_flavour]")
        print("Examples:")
        print("  python3 submit_dataset_aiz_condor.py 50              # 50 directories")
        print("  python3 submit_dataset_aiz_condor.py 100 longlunch   # 100 directories with longlunch")
        print("")
        print("Available job flavours: espresso, microcentury, longlunch, workday, tomorrow, testmatch")
        sys.exit(1)
    
    max_jobs = int(sys.argv[1])
    job_flavour = sys.argv[2] if len(sys.argv) > 2 else "testmatch"
    
    print("=" * 80)
    print("AIZ.C Dataset Batch Processor - CF_v23 Condor Job Generator")
    print("=" * 80)
    
    # Discover dataset
    print("\nDiscovering dataset directories...")
    directories = discover_dataset_directories()
    
    if not directories:
        print("ERROR: No dataset directories found!")
        sys.exit(1)
    
    print(f"Found {len(directories)} directories with input files")
    
    # Analyze dataset
    total_files = sum(d['num_files'] for d in directories)
    total_size = sum(d['size_mb'] for d in directories)
    
    print(f"\nDataset Summary:")
    print(f"  Total directories: {len(directories)}")
    print(f"  Total files: {total_files}")
    print(f"  Total size: {total_size / 1024:.1f} GB")
    print("")
    
    # Group by dataset type
    mc_dirs = [d for d in directories if 'mc' in d['name'].lower()]
    data_dirs = [d for d in directories if 'data' in d['name'].lower()]
    
    print(f"MC16 datasets: {len(mc_dirs)}")
    if mc_dirs:
        print(f"  Sample: {mc_dirs[0]['name']}")
        print(f"           {mc_dirs[0]['num_files']} files, {mc_dirs[0]['size_mb']} MB")
    
    print(f"\nData datasets: {len(data_dirs)}")
    if data_dirs:
        print(f"  Sample: {data_dirs[0]['name']}")
        print(f"           {data_dirs[0]['num_files']} files, {data_dirs[0]['size_mb']} MB")
    
    # Determine which jobs to submit
    num_jobs = min(max_jobs, len(directories))
    selected_dirs = directories[:num_jobs]
    
    print(f"\n{'=' * 80}")
    print(f"Job Submission Plan:")
    print(f"{'=' * 80}")
    print(f"Number of jobs to submit: {num_jobs} / {len(directories)} available")
    print(f"Job flavour: {job_flavour}")
    print(f"Each job processes one dataset directory")
    
    total_selected_files = sum(d['num_files'] for d in selected_dirs)
    total_selected_size = sum(d['size_mb'] for d in selected_dirs)
    
    print(f"\nSelected jobs will process:")
    print(f"  Total files: {total_selected_files}")
    print(f"  Total size: {total_selected_size / 1024:.1f} GB")
    print(f"  Avg files/job: {total_selected_files / num_jobs:.0f}")
    print(f"  Avg size/job: {total_selected_size / num_jobs / 1024:.1f} GB")
    
    # Verify required files exist
    required_files = ["run_aiz_dataset_job.sh", "AIZ.C", "TLVUtils.cxx"]
    missing_files = [f for f in required_files if not Path(f).exists()]
    
    if missing_files:
        print(f"\nERROR: Missing required files: {', '.join(missing_files)}")
        print("Please create run_aiz_dataset_job.sh first")
        sys.exit(1)
    
    # Make script executable
    os.chmod("run_aiz_dataset_job.sh", 0o755)
    
    # Create log directory
    log_dir = Path("condor_logs")
    log_dir.mkdir(exist_ok=True)
    
    # Create submission file
    submission_file = "aiz_dataset_condor_jobs.sub"
    print(f"\nCreating submission file: {submission_file}")
    
    with open(submission_file, 'w') as f:
        f.write("# HTCondor job submission file for AIZ.C dataset processing\n")
        f.write(f"# Processing {num_jobs} dataset directories from CF_v23\n")
        f.write(f"# Submit with: condor_submit {submission_file}\n\n")
        
        for job_id, dir_info in enumerate(selected_dirs):
            job_desc = create_condor_job(dir_info, job_id, job_flavour)
            f.write(job_desc)
    
    print(f"✓ Created {submission_file}")
    
    print(f"\nFirst 10 job configurations:")
    for job_id, dir_info in enumerate(selected_dirs[:10]):
        print(f"  Job {job_id:3d}: {dir_info['name'][:60]}")
        print(f"           {dir_info['num_files']:4d} files, {dir_info['size_mb']:6d} MB")
    if num_jobs > 10:
        print(f"  ... and {num_jobs - 10} more jobs")
    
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
        print(f"  Job details:     condor_q ludovica -af ClusterId JobStatus ProcessId")
        print(f"  Job statistics:  condor_q ludovica -af JobStatus | sort | uniq -c")
        print(f"  Check logs:      tail -f condor_logs/aiz_dataset_job_*.log")
        print(f"  Merge results:   ./merge_dataset_aiz_results.sh")
    else:
        print(f"\n✗ Failed to submit jobs (exit code: {result.returncode})")
        sys.exit(1)

if __name__ == "__main__":
    main()

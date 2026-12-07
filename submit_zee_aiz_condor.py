#!/usr/bin/env python3
"""
Batch job generator for AIZ.C on Z→ee MC16 sample (361106)
Submits Condor jobs to process the 216-file Z→ee dataset
"""

import os
import sys
import subprocess
from pathlib import Path
from datetime import datetime

def cleanup_old_backups(submission_file, keep=5):
    """Keep only the last N backup files, delete older ones"""
    backup_pattern = f"{submission_file}.backup_*"
    backups = sorted(Path(".").glob(backup_pattern), key=lambda p: p.stat().st_mtime, reverse=True)
    
    if len(backups) > keep:
        for old_backup in backups[keep:]:
            old_backup.unlink()
            print(f"  → Cleaned up old backup: {old_backup.name}")

def list_backups(submission_file):
    """List available backup files"""
    backup_pattern = f"{submission_file}.backup_*"
    backups = sorted(Path(".").glob(backup_pattern), key=lambda p: p.stat().st_mtime, reverse=True)
    
    if backups:
        print(f"Previous submission files ({len(backups)} backups):")
        for backup in backups[:3]:  # Show last 3
            size_kb = backup.stat().st_size / 1024
            mtime = datetime.fromtimestamp(backup.stat().st_mtime).strftime("%Y-%m-%d %H:%M:%S")
            print(f"  - {backup.name} ({size_kb:.1f} KB, {mtime})")
        if len(backups) > 3:
            print(f"  ... and {len(backups) - 3} more")

def main():
    if len(sys.argv) < 2:
        print("Usage: python3 submit_zee_aiz_condor.py <num_jobs> [job_flavour] [config]")
        print("Examples:")
        print("  python3 submit_zee_aiz_condor.py 8               # 8 jobs (Z→ee, default)")
        print("  python3 submit_zee_aiz_condor.py 8 isY           # 8 jobs processing Y→ee")
        print("  python3 submit_zee_aiz_condor.py 8 longlunch     # 8 jobs with longlunch flavour")
        print("  python3 submit_zee_aiz_condor.py 8 applySagittaBias")
        print("                                                    # Treats 'applySagittaBias' as config (not flavour)")
        print("  python3 submit_zee_aiz_condor.py 8 longlunch 'isY,applyRealisticSagittaBias'")
        print("                                                    # Explicit flavour + config")
        print("")
        print("Special commands:")
        print("  python3 submit_zee_aiz_condor.py --backups        # List previous submission files")
        print("  python3 submit_zee_aiz_condor.py --cleanup        # Remove old backups (keep last 5)")
        print("")
        print("Dataset: Z→ee MC16 (361106)")
        print("  Total files: 216")
        print("  Total size: 32 GB")
        print("")
        print("Condor Job Flavours (resource allocation):")
        print("  espresso, microcentury, longlunch, workday, tomorrow, testmatch, nextweek")
        print("")
        print("Configuration options (comma-separated):")
        print("  isY                        - Process Y→ee (Drell-Yan) instead of Z→ee")
        print("  applySagittaBias           - Apply fixed 0.4% sagitta bias")
        print("  applyRealisticSagittaBias  - Apply pT-dependent realistic sagitta bias")
        print("  FiducialCut                - Apply fiducial cuts")
        print("  FiducialCutEtaonly         - Apply eta-only fiducial cuts")
        print("  FiducialCutCCCF            - Apply CC+CF fiducial cuts")
        print("  FiducialCutCFonly          - Apply CF-only fiducial cuts")
        print("  FiducialCutCCAsym          - Apply CC asymmetric fiducial cuts")
        print("  FiducialCutCCconf          - Apply CC configuration fiducial cuts")
        print("")
        print("Default (no config specified): Z→ee, no bias, no fiducial cuts applied")
        sys.exit(1)
    
    # Handle special commands
    if sys.argv[1] == "--backups":
        list_backups("aiz_zee_condor_jobs.sub")
        sys.exit(0)
    
    if sys.argv[1] == "--cleanup":
        cleanup_old_backups("aiz_zee_condor_jobs.sub", keep=5)
        print("✓ Cleaned up old backups (kept last 5)")
        sys.exit(0)
    
    num_jobs = int(sys.argv[1])
    job_flavour = sys.argv[2] if len(sys.argv) > 2 else "testmatch"
    config = sys.argv[3] if len(sys.argv) > 3 else ""  # Empty string = use AIZ.C defaults (no bias)
    
    print("=" * 80)
    print("AIZ.C Z→ee MC16 Batch Processor - Condor Job Generator")
    print("=" * 80)
    print("")
    
    # Check if job_flavour is actually a configuration flag instead of a Condor flavour
    # Common Condor flavours: espresso, microcentury, longlunch, workday, tomorrow, testmatch, etc.
    # Configuration flags: applySagittaBias, applyRealisticSagittaBias, FiducialCut, etc.
    condor_flavours = ["espresso", "microcentury", "longlunch", "workday", "tomorrow", "testmatch", "nextweek"]
    if job_flavour.lower() not in condor_flavours and not job_flavour.isalpha():
        # It's not a standard Condor flavour
        # Treat it as a configuration flag instead
        if config == "":
            config = job_flavour
            job_flavour = "testmatch"  # Use default
        else:
            # If config is already specified, just override job_flavour with default
            job_flavour = "testmatch"
    elif any(keyword in job_flavour for keyword in ["isY", "Sagitta", "Fiducial", "apply", "Cut"]):
        # Explicitly recognize configuration keywords
        if config == "":
            config = job_flavour
            job_flavour = "testmatch"
        # else keep original job_flavour if config is explicitly specified
    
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
    print(f"  Process: {'Y→ee (Drell-Yan)' if config and 'isY' in config else 'Z→ee'}")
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
    print(f"  Analysis config: {config}")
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
    
    # Create submission file with backup
    submission_file = "aiz_zee_condor_jobs.sub"
    print(f"Creating submission file: {submission_file}")
    
    # Backup existing file if it exists
    if Path(submission_file).exists():
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        backup_file = f"{submission_file}.backup_{timestamp}"
        Path(submission_file).rename(backup_file)
        print(f"  → Backed up previous file to: {backup_file}")
        
        # Clean up old backups, keep only last 5
        cleanup_old_backups(submission_file, keep=5)
    
    print("")
    
    with open(submission_file, 'w') as f:
        f.write("# HTCondor job submission file for AIZ.C Z→ee MC16 processing\n")
        f.write(f"# Processing {actual_num_jobs} jobs on 216-file Z→ee dataset\n")
        f.write(f"# Submit with: condor_submit {submission_file}\n")
        
        for job_id in range(actual_num_jobs):
            # Distribute polynomial indices
            poly_idx = job_id % 8
            
            # Escape config string for Condor: use single quotes around double quotes
            escaped_config = f"'{config}'"
            
            job_desc = f"""
# Condor job for AIZ.C Z→ee - Job {job_id}
Universe                = vanilla
Executable              = run_aiz_zee_condor.sh
Arguments               = {job_id} {poly_idx} {actual_num_jobs} {escaped_config}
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

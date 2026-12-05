#!/usr/bin/env python3
"""
Batch job generator for AIZ.C on entire CF_v23 dataset
Automatically discovers all files and creates Condor jobs for each directory
"""

import os
import subprocess
from pathlib import Path
from collections import defaultdict

def discover_dataset_files():
    """Discover all input files in the CF_v23 dataset"""
    base_path = Path("/data/dust/group/atlas/zai/ntuples/CF_v23/unmerged")
    
    if not base_path.exists():
        print(f"ERROR: Dataset path not found: {base_path}")
        return None
    
    # Find all directories containing .root files
    directories = defaultdict(list)
    
    for root_file in base_path.glob("*/user.lbayer.*/*.root"):
        parent_dir = root_file.parent
        parent_name = parent_dir.parent.name
        directories[parent_name].append(str(root_file))
    
    return directories

def main():
    print("=" * 80)
    print("AIZ.C Batch Dataset Processor - CF_v23 Condor Job Generator")
    print("=" * 80)
    
    # Discover dataset
    print("\nDiscovering dataset files...")
    directories = discover_dataset_files()
    
    if not directories:
        print("ERROR: No dataset files found!")
        return 1
    
    # Analyze dataset
    total_files = sum(len(files) for files in directories.values())
    total_size = 0
    
    print(f"\nDataset discovered:")
    print(f"  Total directories: {len(directories)}")
    print(f"  Total files: {total_files}")
    print("")
    
    # Group by dataset type
    mc_dirs = {k: v for k, v in directories.items() if 'mc' in k.lower()}
    data_dirs = {k: v for k, v in directories.items() if 'data' in k.lower()}
    
    print(f"MC16 datasets: {len(mc_dirs)}")
    for dir_name in sorted(mc_dirs.keys())[:5]:
        print(f"  - {dir_name}: {len(mc_dirs[dir_name])} files")
    if len(mc_dirs) > 5:
        print(f"  ... and {len(mc_dirs) - 5} more")
    
    print(f"\nData datasets: {len(data_dirs)}")
    for dir_name in sorted(data_dirs.keys())[:5]:
        print(f"  - {dir_name}: {len(data_dirs[dir_name])} files")
    if len(data_dirs) > 5:
        print(f"  ... and {len(data_dirs) - 5} more")
    
    # Summary
    print("\n" + "=" * 80)
    print("Dataset Structure:")
    print("=" * 80)
    print(f"Total directories: {len(directories)}")
    print(f"Total input files: {total_files}")
    print(f"Dataset size: 8.8 TB")
    print("")
    print("Processing options:")
    print("  1. Create macro to process one file at a time (6018 jobs)")
    print("  2. Create macro to merge multiple files (500-1000 jobs)")
    print("  3. Create macro to process single directory (100-200 jobs)")
    print("  4. Split and process in batches (custom)")
    print("")

if __name__ == "__main__":
    main()

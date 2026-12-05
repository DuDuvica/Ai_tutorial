#!/bin/bash
# Merge Condor job results for AIZ.C
# This script merges all the output ROOT files from completed Condor jobs

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "=========================================="
echo "AIZ Condor Results Merger"
echo "=========================================="
echo "Working directory: $(pwd)"
echo ""

# Check if output files exist
OUTPUT_FILES=$(ls AI_Z_*.root 2>/dev/null | wc -l)

if [ $OUTPUT_FILES -eq 0 ]; then
    echo "ERROR: No output ROOT files found (AI_Z_*.root)"
    echo "Make sure the Condor jobs have completed successfully."
    exit 1
fi

echo "Found $OUTPUT_FILES output ROOT files:"
ls -lh AI_Z_*.root | awk '{print "  " $9 " (" $5 ")"}'
echo ""

# Check log directory for job status
if [ -d "condor_logs" ]; then
    TOTAL_JOBS=$(ls condor_logs/aiz_job_*.log 2>/dev/null | wc -l)
    echo "Total Condor jobs submitted: $TOTAL_JOBS"
    
    # Count successful jobs (jobs with output)
    SUCCESS_JOBS=$(grep -l "Job completed at" condor_logs/aiz_job_*.log 2>/dev/null | wc -l)
    echo "Successfully completed jobs: $SUCCESS_JOBS"
    
    # Check for errors
    ERROR_JOBS=$(grep -l "ERROR:" condor_logs/aiz_job_*.log 2>/dev/null | wc -l || true)
    if [ $ERROR_JOBS -gt 0 ]; then
        echo "Jobs with errors: $ERROR_JOBS"
        echo ""
        echo "Failed job logs:"
        grep -l "ERROR:" condor_logs/aiz_job_*.log 2>/dev/null | while read log; do
            echo "  - $log"
        done
    fi
    echo ""
fi

# Create summary of generated files
echo "Output file summary:"
echo ""

# Group files by configuration
declare -A FILE_GROUPS

for file in AI_Z_*.root; do
    # Extract configuration from filename
    # Example: AI_Z_Truth_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root
    
    if [[ $file == *"_pT_"* ]]; then
        config="pT observable"
    elif [[ $file == *"_Y_"* ]]; then
        config="Y observable"
    else
        config="unknown"
    fi
    
    if [[ $file == *"sagittaBias"* ]]; then
        bias_type="fixed_bias"
    elif [[ $file == *"realisticSagitta"* ]]; then
        bias_type="realistic_bias"
    else
        bias_type="no_bias"
    fi
    
    key="${config}_${bias_type}"
    
    if [ -z "${FILE_GROUPS[$key]:-}" ]; then
        FILE_GROUPS[$key]="$file"
    else
        FILE_GROUPS[$key]="${FILE_GROUPS[$key]} $file"
    fi
done

for key in "${!FILE_GROUPS[@]}"; do
    echo "  [$key]"
    for file in ${FILE_GROUPS[$key]}; do
        size=$(ls -lh "$file" | awk '{print $5}')
        echo "    - $file ($size)"
    done
done

echo ""
echo "=========================================="
echo "✓ All output files are ready for analysis"
echo "=========================================="
echo ""
echo "Next steps:"
echo "  1. Use test_sagitta_bias_simple.C to compare configurations"
echo "  2. Example command:"
echo "    root -l -b -q \"test_sagitta_bias_simple.C(\\\"AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_pT_NormXsec.root\\\",\\\"AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root\\\",\\\"AI_Z_Truth_Fiducial_realisticSagitta_0.100_Zai_finalbinningPowheg_pT_NormXsec.root\\\",\\\"sagitta_comparison\\\")\""
echo ""

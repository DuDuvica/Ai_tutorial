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
    # Match the actual naming pattern: aiz_zee_job_*.log
    TOTAL_JOBS=$(ls condor_logs/aiz_zee_job_*.log 2>/dev/null | wc -l)
    echo "Total Condor jobs submitted: $TOTAL_JOBS"
    
    # Count successful jobs (jobs with output)
    SUCCESS_JOBS=$(grep -l "Job completed at" condor_logs/aiz_zee_job_*.log 2>/dev/null | wc -l)
    echo "Successfully completed jobs: $SUCCESS_JOBS"
    
    # Check for errors
    ERROR_JOBS=$(grep -l "ERROR:" condor_logs/aiz_zee_job_*.log 2>/dev/null | wc -l || true)
    if [ $ERROR_JOBS -gt 0 ]; then
        echo "Jobs with errors: $ERROR_JOBS"
        echo ""
        echo "Failed job logs:"
        grep -l "ERROR:" condor_logs/aiz_zee_job_*.log 2>/dev/null | while read log; do
            echo "  - $log"
        done
    fi
    echo ""
fi

# Create summary of generated files
echo "Output file summary:"
echo ""

# Group files by configuration type
declare -A FILE_GROUPS

for file in AI_Z_*.root; do
    # Extract configuration from filename
    # Example: AI_Z_Truth_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec_job000.root
    
    # Determine observable type (pT or Y)
    if [[ $file == *"_pT_"* ]]; then
        observable="pT observable"
    elif [[ $file == *"_Y_"* ]]; then
        observable="Y observable"
    else
        observable="unknown observable"
    fi
    
    # Determine bias type
    if [[ $file == *"realisticSagitta"* ]]; then
        bias_type="realistic_bias"
    elif [[ $file == *"sagittaBias"* ]]; then
        bias_type="fixed_0.4%_bias"
    else
        bias_type="no_bias"
    fi
    
    # Determine fiducial cuts applied
    if [[ $file == *"Fiducial"* ]]; then
        fiducial="with_fiducial_cuts"
    else
        fiducial="no_fiducial_cuts"
    fi
    
    # Create key from configuration
    key="${observable}_${bias_type}_${fiducial}"
    
    # Initialize array entry if needed
    if [ -z "${FILE_GROUPS[$key]:-}" ]; then
        FILE_GROUPS[$key]="$file"
    else
        FILE_GROUPS[$key]="${FILE_GROUPS[$key]} $file"
    fi
done

# Display grouped files
for key in "${!FILE_GROUPS[@]}"; do
    echo "  [$key]"
    for file in ${FILE_GROUPS[$key]}; do
        size=$(ls -lh "$file" | awk '{print $5}')
        # Extract job number from filename if present
        if [[ $file =~ job([0-9]+) ]]; then
            job_num="${BASH_REMATCH[1]}"
            echo "    - $file ($size) [Job $job_num]"
        else
            echo "    - $file ($size)"
        fi
    done
done

echo ""
echo "=========================================="
echo "Merging ROOT files by configuration type"
echo "=========================================="
echo ""

# Merge files by configuration type
MERGE_COUNT=0

# Function to merge files matching a pattern
merge_by_pattern() {
    local pattern=$1
    local output_name=$2
    local matching_files=$(ls AI_Z_*${pattern}*.root 2>/dev/null | grep -v "^AI_Z_merged" || true)
    
    if [ -z "$matching_files" ]; then
        return
    fi
    
    local file_count=$(echo "$matching_files" | wc -w)
    
    if [ $file_count -eq 1 ]; then
        # Only one file, just copy it
        single_file=$(echo "$matching_files" | awk '{print $1}')
        echo "  - Single file for $output_name: $single_file (copying)"
        cp "$single_file" "AI_Z_merged_${output_name}.root"
    elif [ $file_count -gt 1 ]; then
        # Multiple files, use hadd to merge
        echo "  - Merging $file_count files for $output_name..."
        hadd -f -q "AI_Z_merged_${output_name}.root" $matching_files
        echo "    ✓ Created AI_Z_merged_${output_name}.root"
        MERGE_COUNT=$((MERGE_COUNT + 1))
    fi
}

# Merge files by configuration
if [[ $(ls AI_Z_*sagittaBias*.root 2>/dev/null | wc -l) -gt 0 ]]; then
    echo "Fixed 0.4% sagitta bias results:"
    merge_by_pattern "sagittaBias" "sagittaBias"
fi

if [[ $(ls AI_Z_*realisticSagitta*.root 2>/dev/null | wc -l) -gt 0 ]]; then
    echo "Realistic sagitta bias results:"
    merge_by_pattern "realisticSagitta" "realisticSagitta"
fi

if [[ $(ls AI_Z_*Fiducial*.root 2>/dev/null | wc -l) -gt 0 ]]; then
    echo "Fiducial cuts results:"
    merge_by_pattern "Fiducial" "fiducialCuts"
fi

# Also create a master merged file from all job outputs
echo ""
echo "Creating master merged file from all job outputs..."
if ls AI_Z_Truth*job*.root 1>/dev/null 2>&1; then
    # Count and merge all job files
    job_file_count=$(ls AI_Z_*job*.root 2>/dev/null | wc -l)
    echo "  - Merging $job_file_count job output files..."
    hadd -f -q "AI_Z_merged_all.root" AI_Z_*job*.root
    echo "  ✓ Created AI_Z_merged_all.root"
    MERGE_COUNT=$((MERGE_COUNT + 1))
fi

echo ""
echo "=========================================="
echo "✓ Merge complete: Created $MERGE_COUNT merged file(s)"
echo "=========================================="
echo ""

# List all merged files
echo "Merged output files:"
if ls AI_Z_merged*.root 1>/dev/null 2>&1; then
    ls -lh AI_Z_merged*.root | awk '{printf "  %-50s %10s\n", $9, $5}'
else
    echo "  (No merged files created)"
fi

echo "=========================================="
echo "Analysis ready!"
echo "=========================================="
echo ""
echo "Next steps:"
echo ""
echo "1. Verify merged files:"
echo "   root -l -b -q -e 'TFile f(\"AI_Z_merged_all.root\"); f.ls();'"
echo ""
echo "2. Compare configurations (baseline vs bias):"
echo "   root -l -b -q test_sagitta_bias_simple.C"
echo ""
echo "3. For detailed analysis, use histograms from:"
echo "   - AI_Z_merged_all.root (all job results combined)"
echo "   - AI_Z_merged_sagittaBias.root (fixed bias only)"
echo "   - AI_Z_merged_realisticSagitta.root (realistic bias only)"
echo "   - AI_Z_merged_fiducialCuts.root (fiducial cuts only)"
echo ""
echo "Available histograms in merged files can be listed with:"
echo "   root -l -b -q -e 'TFile f(\"AI_Z_merged_all.root\"); f.ls();'"
echo ""

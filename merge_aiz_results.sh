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
    SUCCESS_JOBS=$(grep -l "Job completed at" condor_logs/aiz_zee_job_*.log 2>/dev/null | wc -l || true)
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

# Merge files by configuration type (each separately)
echo "Merging files by configuration type..."
echo ""

# Find all unique configuration prefixes by looking at job files
declare -A config_prefixes

for file in AI_Z_*job*.root; do
    # Extract prefix: AI_Z_Truth_realisticSagitta_0.100_Zai_finalbinningPowheg_pT_NormXsec_job000.root
    # -> AI_Z_Truth_realisticSagitta_0.100_Zai_finalbinningPowheg_pT_NormXsec
    prefix="${file%_job*}"
    config_prefixes["$prefix"]=1
done

# Merge files for each unique configuration
for config_prefix in "${!config_prefixes[@]}"; do
    matching_files=$(ls "${config_prefix}"_job*.root 2>/dev/null | sort -V)
    file_count=$(echo "$matching_files" | wc -w)
    
    if [ $file_count -gt 0 ]; then
        merged_filename="${config_prefix}.root"
        echo "  Configuration: $(basename "$config_prefix")"
        echo "  - Merging $file_count job output files..."
        
        # Use hadd without -q flag (not supported in some versions)
        hadd -f "$merged_filename" $matching_files > /dev/null 2>&1
        
        if [ -f "$merged_filename" ]; then
            size=$(ls -lh "$merged_filename" | awk '{print $5}')
            echo "    ✓ Created $merged_filename ($size)"
            MERGE_COUNT=$((MERGE_COUNT + 1))
        else
            echo "    ✗ Failed to create $merged_filename"
        fi
        echo ""
    fi
done

echo ""
echo "=========================================="
echo "✓ Merge complete: Created $MERGE_COUNT merged file(s)"
echo "=========================================="
echo ""

# List all merged files
echo "Merged output files:"
# List configuration-prefixed files (AI_Z_Truth_*.root without _job)
if ls AI_Z_Truth*[!0-9].root 1>/dev/null 2>&1; then
    # This matches AI_Z_Truth_*.root files but not those ending with job numbers
    ls -lh AI_Z_Truth*[!0-9].root 2>/dev/null | awk '{printf "  %-55s %8s\n", $9, $5}'
fi

if ! ls AI_Z_Truth*[!0-9].root 1>/dev/null 2>&1; then
    echo "  (No merged files created)"
fi

echo "=========================================="
echo "Analysis ready!"
echo "=========================================="
echo ""
echo "Next steps:"
echo ""
echo "1. Verify merged files:"
echo "   root -l -b -q -e 'TFile f(\"AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root\"); f.ls();'"
echo ""
echo "2. Compare configurations (baseline vs bias):"
echo "   root -l -b -q test_sagitta_bias_simple.C"
echo ""
echo "3. For detailed analysis, use histograms from:"
echo "   - AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root (baseline, no bias)"
echo "   - AI_Z_Truth_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root (fixed 0.4% bias)"
echo "   - AI_Z_Truth_realisticSagitta_0.100_Zai_finalbinningPowheg_pT_NormXsec.root (realistic bias)"
echo ""
echo "Available histograms in merged files can be listed with:"
echo "   root -l -b -q -e 'TFile f(\"AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root\"); f.ls();'"
echo ""

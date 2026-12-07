#!/bin/bash
# Example script: Trace an output file back to its input files

TARGET_FILE="AI_Z_Truth_realisticSagitta_0.100_Zai_finalbinningPowheg_pT_NormXsec_job000.root"

echo "=============================================="
echo "FILE TRACING EXAMPLE"
echo "=============================================="
echo ""
echo "Target file: $TARGET_FILE"
echo ""

# Step 1: Extract job ID from filename
echo "STEP 1: Extract Job ID"
echo "──────────────────────"
if [[ $TARGET_FILE =~ job([0-9]+) ]]; then
    JOB_ID="${BASH_REMATCH[1]}"
    echo "✓ Job ID extracted: $JOB_ID"
else
    echo "ERROR: Could not extract job ID from filename"
    exit 1
fi
echo ""

# Step 2: Check Condor logs
echo "STEP 2: Check Condor Log Files"
echo "──────────────────────────────"
LOG_FILE="condor_logs/aiz_zee_job_${JOB_ID}.log"
OUT_FILE="condor_logs/aiz_zee_job_${JOB_ID}.out"
ERR_FILE="condor_logs/aiz_zee_job_${JOB_ID}.err"

if [ -f "$LOG_FILE" ]; then
    echo "✓ Log file found: $LOG_FILE"
    echo "  Size: $(du -h "$LOG_FILE" | awk '{print $1}')"
else
    echo "✗ Log file not found: $LOG_FILE"
fi

if [ -f "$OUT_FILE" ]; then
    echo "✓ Output log found: $OUT_FILE"
    echo "  Size: $(du -h "$OUT_FILE" | awk '{print $1}')"
else
    echo "✗ Output log not found: $OUT_FILE"
fi

if [ -f "$ERR_FILE" ]; then
    echo "✓ Error log found: $ERR_FILE"
    echo "  Size: $(du -h "$ERR_FILE" | awk '{print $1}')"
else
    echo "✗ Error log not found: $ERR_FILE"
fi
echo ""

# Step 3: Check job execution status
echo "STEP 3: Job Execution Status"
echo "────────────────────────────"
if grep -q "Job terminated" "$LOG_FILE" 2>/dev/null; then
    echo "✓ Job completed successfully"
    # Extract return code
    RETURN_CODE=$(grep "Normal termination (return value" "$LOG_FILE" 2>/dev/null | tail -1 | grep -oP '\d+')
    if [ -n "$RETURN_CODE" ]; then
        echo "  Return code: $RETURN_CODE"
    fi
else
    echo "⚠ Job status: Check log file for details"
fi
echo ""

# Step 4: Find input files
echo "STEP 4: Input Files Used"
echo "────────────────────────"

# Method A: Get from job output log
if [ -f "$OUT_FILE" ]; then
    NUM_INPUT_FILES=$(grep -c "Adding file" "$OUT_FILE" 2>/dev/null || echo "0")
    if [ "$NUM_INPUT_FILES" -gt 0 ]; then
        echo "✓ Found input file information in job output:"
        echo "  Number of input files: $NUM_INPUT_FILES"
        echo ""
        echo "  Input files processed:"
        grep "Adding file" "$OUT_FILE" 2>/dev/null | head -5 | sed 's/^/    /'
        
        REMAINING=$((NUM_INPUT_FILES - 5))
        if [ $REMAINING -gt 0 ]; then
            echo "    ... and $REMAINING more files"
        fi
    else
        echo "⚠ No explicit input file list found in output"
    fi
fi
echo ""

# Method B: Calculate from job distribution
echo "STEP 5: Calculate Input Range (from Job Distribution)"
echo "──────────────────────────────────────────────────────"

# Check how many jobs were submitted
NUM_JOBS=$(ls condor_logs/aiz_zee_job_*.log 2>/dev/null | wc -l)
echo "Total Condor jobs submitted: $NUM_JOBS"

TOTAL_FILES=216  # Known constant for this dataset
FILES_PER_JOB=$((TOTAL_FILES / NUM_JOBS))

START_IDX=$((JOB_ID * FILES_PER_JOB))
END_IDX=$((START_IDX + FILES_PER_JOB - 1))

echo "Dataset: 216 total files in /data/dust/group/atlas/zai/ntuples/CF_v23/unmerged/"
echo ""
echo "Job distribution ($NUM_JOBS jobs):"
echo "  Files per job: $FILES_PER_JOB"
echo "  Job $JOB_ID processes files: $START_IDX to $END_IDX"
echo ""

# Step 6: Show file details
echo "STEP 6: Output File Details"
echo "───────────────────────────"
if [ -f "$TARGET_FILE" ]; then
    SIZE=$(ls -lh "$TARGET_FILE" | awk '{print $5}')
    MOD_TIME=$(ls -l "$TARGET_FILE" | awk '{print $6, $7, $8}')
    echo "✓ Output file exists"
    echo "  Filename: $TARGET_FILE"
    echo "  Size: $SIZE"
    echo "  Modified: $MOD_TIME"
    
    # Check ROOT file integrity
    echo ""
    echo "  ROOT file validation:"
    root -l -b -q -e "
        TFile f(\"$TARGET_FILE\");
        if (f.IsZombie()) {
            cout << \"    ✗ File is corrupted\" << endl;
        } else {
            cout << \"    ✓ File is valid\" << endl;
            cout << \"    Objects in file:\" << endl;
            f.ls();
            f.Close();
        }
    " 2>/dev/null | head -20
else
    echo "✗ Output file not found: $TARGET_FILE"
fi
echo ""

echo "=============================================="
echo "TRACING COMPLETE"
echo "=============================================="
echo ""
echo "Summary for Job $JOB_ID:"
echo "  - Processed files at indices: $START_IDX-$END_IDX"
echo "  - Total input files: $FILES_PER_JOB"
echo "  - Configuration: realisticSagitta_0.100 (from filename)"
echo "  - Observable: pT (from filename)"
echo "  - Log files in: condor_logs/aiz_zee_job_${JOB_ID}.{log,out,err}"
echo ""
echo "To view more details:"
echo "  grep 'Adding file' $OUT_FILE        # See all input files"
echo "  tail -50 $OUT_FILE                   # See job output"
echo "  root -l -b -q -e 'TFile f(\"$TARGET_FILE\"); f.ls();'  # Inspect histograms"
echo ""


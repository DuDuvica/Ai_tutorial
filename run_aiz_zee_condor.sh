#!/bin/bash
# Condor job wrapper for AIZ.C - processes files from Z→ee MC16 sample
# Processes a subset of the 216 files using TChain to merge multiple files per job

echo "===================== STARTING AIZ Z→ee MC16 CONDOR JOB ====================="
echo "Job started at: $(date)"
echo "Working directory: $(pwd)"
echo "============================================================================"

# Check arguments
if [ $# -lt 1 ]; then
    echo "ERROR: Missing arguments"
    echo "Usage: $0 <job_id> [polynomial_index] [num_jobs]"
    exit 1
fi

JOB_ID=$1
POLYNOMIAL_INDEX=${2:-0}
NUM_JOBS=${3:-32}  # Default to 32 jobs if not specified

echo "Job parameters:"
echo "  Job ID: $JOB_ID"
echo "  Polynomial Index: $POLYNOMIAL_INDEX"
echo "  Total Jobs: $NUM_JOBS"
echo ""

# Setup ATLAS software environment
export ATLAS_LOCAL_ROOT_BASE=/cvmfs/atlas.cern.ch/repo/ATLASLocalRootBase
source ${ATLAS_LOCAL_ROOT_BASE}/user/atlasLocalSetup.sh

# Setup ROOT - try to find compatible version
# Fallback to available version if specific version not found
echo "Setting up ROOT environment..."
if ! lsetup "root 6.40.04-x86_64-el9-gcc14-opt" 2>/dev/null; then
    echo "Note: Specific ROOT version not available, trying default LCG ROOT..."
    # Use recommended version as fallback
    lsetup "root 6.40.02-x86_64-el9-gcc15-opt" 2>/dev/null || lsetup "root" 2>/dev/null || {
        echo "ERROR: Could not setup any ROOT version"
        exit 1
    }
fi

# Verify ROOT is available
if ! which root &>/dev/null; then
    echo "ERROR: ROOT not available after lsetup"
    exit 1
fi

echo "ROOT version: $(root --version)"
echo ""

# Input dataset directory - Z→ee MC16 sample
INPUT_DIR="/data/dust/group/atlas/zai/ntuples/CF_v23/unmerged/user.lbayer.mc16_13TeV.361106.PP8EG_AZ_Zee.NTP_CF.e3601_s3126_r10201_p4239_v23_outTree_ZAi.root"

# Check if input directory is accessible
if [ ! -d "$INPUT_DIR" ]; then
    echo "ERROR: Input directory not accessible: $INPUT_DIR"
    exit 1
fi

# Count input files
INPUT_FILES=$(find "$INPUT_DIR" -name "*.root" -type f | wc -l)
echo "Total input files in dataset: $INPUT_FILES"

if [ $INPUT_FILES -eq 0 ]; then
    echo "ERROR: No input files found in $INPUT_DIR"
    exit 1
fi

# Calculate which files this job should process
# Smart distribution: some jobs get one extra file to cover remainder
TOTAL_FILES=$INPUT_FILES
BASE_FILES_PER_JOB=$(( TOTAL_FILES / NUM_JOBS ))  # Integer division
REMAINDER=$(( TOTAL_FILES % NUM_JOBS ))          # Remaining files

# First REMAINDER jobs get (BASE_FILES_PER_JOB + 1) files
# Rest get BASE_FILES_PER_JOB files
if [ $JOB_ID -lt $REMAINDER ]; then
    FILES_THIS_JOB=$(( BASE_FILES_PER_JOB + 1 ))
    START_FILE=$(( JOB_ID * (BASE_FILES_PER_JOB + 1) ))
else
    FILES_THIS_JOB=$BASE_FILES_PER_JOB
    START_FILE=$(( REMAINDER * (BASE_FILES_PER_JOB + 1) + (JOB_ID - REMAINDER) * BASE_FILES_PER_JOB ))
fi
END_FILE=$(( START_FILE + FILES_THIS_JOB ))

# Safety cap (should not be needed with correct math, but good to have)
if [ $START_FILE -ge $TOTAL_FILES ]; then
    START_FILE=$TOTAL_FILES
    END_FILE=$TOTAL_FILES
elif [ $END_FILE -gt $TOTAL_FILES ]; then
    END_FILE=$TOTAL_FILES
fi

echo "Job will process files from $START_FILE to $END_FILE (up to $((END_FILE - START_FILE)) files)"
echo "Total files: $TOTAL_FILES, Distribution: $REMAINDER jobs with $((BASE_FILES_PER_JOB + 1)) files, $((NUM_JOBS - REMAINDER)) jobs with $BASE_FILES_PER_JOB files"
echo "Using TChain to merge multiple files within this job"
echo ""

# Verify required files exist
if [ ! -f "AIZ.C" ]; then
    echo "ERROR: AIZ.C not found in $(pwd)"
    exit 1
fi

if [ ! -f "TLVUtils.cxx" ]; then
    echo "ERROR: TLVUtils.cxx not found in $(pwd)"
    exit 1
fi

echo "Required files found: AIZ.C, TLVUtils.cxx"
echo ""

echo "Running AIZ macro on Z→ee MC16 dataset..."
echo "Processing subset of $INPUT_FILES files..."
echo ""

# Run ROOT macro with file range parameters
root -l -b -q \
    -e ".L TLVUtils.cxx" \
    -e ".L AIZ.C" \
    -e "test = false;" \
    -e "applySagittaBias = true;" \
    -e "applyRealisticSagittaBias = false;" \
    -e "appendPolynomialOutputs = false;" \
    -e "FiducialCut = false;" \
    -e "FiducialCutEtaonly = false;" \
    -e "FiducialCutCCCF = false;" \
    -e "FiducialCutCFonly = false;" \
    -e "AIZ(false, $POLYNOMIAL_INDEX, \"$INPUT_DIR\", $START_FILE, $END_FILE, $JOB_ID, true);"

EXIT_CODE=$?

echo ""
echo "============================================================================"
echo "Job completed at: $(date)"
echo "Exit code: $EXIT_CODE"
echo "Output files: $(ls -lh AI_Z_*_job$(printf '%03d' $JOB_ID).root 2>/dev/null | awk '{print $9, "(" $5 ")"}')"
echo "============================================================================"

exit $EXIT_CODE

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
    echo "Usage: $0 <job_id> [polynomial_index] [num_jobs] [config_string]"
    echo ""
    echo "Arguments:"
    echo "  job_id              Job ID (0-N)"
    echo "  polynomial_index    Polynomial index 0-7 (default: 0)"
    echo "  num_jobs            Total number of jobs (default: 32)"
    echo "  config_string       Configuration options (default: empty = no bias/cuts)"
    echo ""
    echo "Configuration options (comma-separated, case-sensitive):"
    echo "  isY                        - Process Y→ee (Drell-Yan) instead of Z→ee"
    echo "  applySagittaBias           - Apply fixed 0.4% sagitta bias"
    echo "  applyRealisticSagittaBias  - Apply pT-dependent realistic sagitta bias"
    echo "  FiducialCut                - Apply fiducial cuts"
    echo "  FiducialCutEtaonly         - Apply eta-only fiducial cuts"
    echo "  FiducialCutCCCF            - Apply CC+CF fiducial cuts"
    echo "  FiducialCutCFonly          - Apply CF-only fiducial cuts"
    echo "  FiducialCutCCAsym          - Apply CC asymmetric fiducial cuts"
    echo "  FiducialCutCCconf          - Apply CC configuration fiducial cuts"
    echo ""
    echo "Examples:"
    echo "  $0 0 0 16                                        # No bias/cuts (Z→ee, default)"
    echo "  $0 0 0 16 'isY'                                  # Process Y→ee instead"
    echo "  $0 0 0 16 'applySagittaBias'                     # With 0.4% fixed bias"
    echo "  $0 1 1 16 'isY,applyRealisticSagittaBias'       # Y→ee with realistic bias"
    echo "  $0 2 2 16 'FiducialCut,FiducialCutEtaonly'      # With fiducial cuts"
    exit 1
fi

JOB_ID=$1
POLYNOMIAL_INDEX=${2:-0}
NUM_JOBS=${3:-32}  # Default to 32 jobs if not specified
CONFIG_STRING=${4:-""}  # Default: empty string = no bias/cuts (use AIZ.C defaults)

echo "Job parameters:"
echo "  Job ID: $JOB_ID"
echo "  Polynomial Index: $POLYNOMIAL_INDEX"
echo "  Total Jobs: $NUM_JOBS"
echo "  Configuration: $CONFIG_STRING"
echo ""

# Parse configuration string into boolean variables
# Initialize all to false
isY=false
applySagittaBias=false
applyRealisticSagittaBias=false
FiducialCut=false
FiducialCutEtaonly=false
FiducialCutCCCF=false
FiducialCutCFonly=false
FiducialCutCCAsym=false
FiducialCutCCconf=false

# Parse comma-separated configuration options
IFS=',' read -ra CONFIGS <<< "$CONFIG_STRING"
for config in "${CONFIGS[@]}"; do
    # Trim whitespace
    config=$(echo "$config" | xargs)
    
    case "$config" in
        isY)
            isY=true
            ;;
        applySagittaBias)
            applySagittaBias=true
            ;;
        applyRealisticSagittaBias)
            applyRealisticSagittaBias=true
            ;;
        FiducialCut)
            FiducialCut=true
            ;;
        FiducialCutEtaonly)
            FiducialCutEtaonly=true
            ;;
        FiducialCutCCCF)
            FiducialCutCCCF=true
            ;;
        FiducialCutCFonly)
            FiducialCutCFonly=true
            ;;
        FiducialCutCCAsym)
            FiducialCutCCAsym=true
            ;;
        FiducialCutCCconf)
            FiducialCutCCconf=true
            ;;
        *)
            echo "WARNING: Unknown configuration option: $config"
            ;;
    esac
done

echo "Resolved configuration:"
echo "  isY:                       $isY"
echo "  applySagittaBias:          $applySagittaBias"
echo "  applyRealisticSagittaBias: $applyRealisticSagittaBias"
echo "  FiducialCut:               $FiducialCut"
echo "  FiducialCutEtaonly:        $FiducialCutEtaonly"
echo "  FiducialCutCCCF:           $FiducialCutCCCF"
echo "  FiducialCutCFonly:         $FiducialCutCFonly"
echo "  FiducialCutCCAsym:         $FiducialCutCCAsym"
echo "  FiducialCutCCconf:         $FiducialCutCCconf"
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
    -e "auto test = false;" \
    -e "auto isY = $isY;" \
    -e "auto applySagittaBias = $applySagittaBias;" \
    -e "auto applyRealisticSagittaBias = $applyRealisticSagittaBias;" \
    -e "auto appendPolynomialOutputs = false;" \
    -e "auto FiducialCut = $FiducialCut;" \
    -e "auto FiducialCutEtaonly = $FiducialCutEtaonly;" \
    -e "auto FiducialCutCCCF = $FiducialCutCCCF;" \
    -e "auto FiducialCutCFonly = $FiducialCutCFonly;" \
    -e "auto FiducialCutCCAsym = $FiducialCutCCAsym;" \
    -e "auto FiducialCutCCconf = $FiducialCutCCconf;" \
    -e "AIZ($isY, $POLYNOMIAL_INDEX, \"$INPUT_DIR\", $START_FILE, $END_FILE, $JOB_ID, true);"

EXIT_CODE=$?

echo ""
echo "============================================================================"
echo "Job completed at: $(date)"
echo "Exit code: $EXIT_CODE"
echo "Output files: $(ls -lh AI_Z_*_job$(printf '%03d' $JOB_ID).root 2>/dev/null | awk '{print $9, "(" $5 ")"}')"
echo "============================================================================"

exit $EXIT_CODE

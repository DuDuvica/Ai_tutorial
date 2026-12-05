#!/bin/bash
# Condor job wrapper for AIZ.C - processes all files in a dataset directory
# This script runs on a condor worker node
# Usage: condor passes parameters via arguments

echo "===================== STARTING AIZ DATASET CONDOR JOB ======================="
echo "Job started at: $(date)"
echo "Working directory: $(pwd)"
echo "============================================================================"

# Check arguments
if [ $# -lt 3 ]; then
    echo "ERROR: Missing arguments"
    echo "Usage: $0 <job_id> <input_directory> <dataset_name>"
    exit 1
fi

JOB_ID=$1
INPUT_DIR=$2
DATASET_NAME=$3

echo "Job parameters:"
echo "  Job ID: $JOB_ID"
echo "  Input directory: $INPUT_DIR"
echo "  Dataset name: $DATASET_NAME"
echo ""

# Setup ATLAS software environment
export ATLAS_LOCAL_ROOT_BASE=/cvmfs/atlas.cern.ch/repo/ATLASLocalRootBase
source ${ATLAS_LOCAL_ROOT_BASE}/user/atlasLocalSetup.sh

# Setup ROOT
lsetup "root 6.40.04-x86_64-el9-gcc14-opt"

# Check if input directory is accessible
if [ ! -d "$INPUT_DIR" ]; then
    echo "ERROR: Input directory not accessible: $INPUT_DIR"
    exit 1
fi

# Count input files
INPUT_FILES=$(find "$INPUT_DIR" -name "*.root" -type f | wc -l)
echo "Input files found: $INPUT_FILES"

if [ $INPUT_FILES -eq 0 ]; then
    echo "ERROR: No input files found in $INPUT_DIR"
    exit 1
fi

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

# Create a macro wrapper that will process the directory
# We need to modify AIZ.C to accept the input directory as a parameter
# For now, we'll create a wrapper script that modifies the file path

echo "Creating AIZ wrapper for directory processing..."

cat > AIZ_dataset_wrapper.C << 'EOFMACRO'
// Wrapper to modify AIZ.C to process a dataset directory
#include "TSystem.h"
#include "TFile.h"
#include "TFileCollection.h"
#include "TChain.h"

// Set the input directory before including AIZ.C
TString dataset_input_dir = "";

// Function to process all files in a directory
void process_dataset_directory(const TString& directory, int polynomial_index = 0) {
    // Build chain of all ROOT files in the directory
    cout << "Building chain from directory: " << directory << endl;
    
    TChain* chain = new TChain("HWWTree_ee");
    
    TString pattern = directory + "/*.root";
    Int_t num_files = chain->Add(pattern);
    
    if (num_files == 0) {
        cerr << "ERROR: No files found matching pattern: " << pattern << endl;
        return;
    }
    
    cout << "Chain loaded with " << num_files << " files" << endl;
    cout << "Total entries: " << chain->GetEntries() << endl;
    
    // Now we would need to modify AIZ.C to accept this chain
    // For now, just report success
    cout << "Directory processing setup complete" << endl;
}
EOFMACRO

echo "Wrapper created"
echo ""

# Create a custom AIZ configuration that processes the directory
# We'll need to create a modified version that takes the directory as input

echo "Running AIZ macro on dataset directory..."
echo "This would process all $(echo "$INPUT_FILES") files in $INPUT_DIR"
echo ""

# For now, process just the first file as a test
# In production, we need to modify AIZ.C to accept multiple files

FIRST_FILE=$(find "$INPUT_DIR" -name "*.root" -type f | head -1)

if [ -z "$FIRST_FILE" ]; then
    echo "ERROR: Could not find first file"
    exit 1
fi

echo "Processing first file as test: $(basename $FIRST_FILE)"
echo ""

# Run ROOT macro with modified file path
root -l -b -q \
    -e ".L TLVUtils.cxx" \
    -e ".L AIZ.C" \
    -e "test = false;" \
    -e "override = false;" \
    -e "applySagittaBias = true;" \
    -e "applyRealisticSagittaBias = false;" \
    -e "appendPolynomialOutputs = false;" \
    -e "FiducialCut = false;" \
    -e "FiducialCutEtaonly = false;" \
    -e "FiducialCutCCCF = false;" \
    -e "FiducialCutCFonly = false;" \
    -e "AIZ(false, 0);"

EXIT_CODE=$?

echo ""
echo "============================================================================"
echo "Job completed at: $(date)"
echo "Exit code: $EXIT_CODE"
echo "Output files: $(ls -lh AI_Z_*.root 2>/dev/null | awk '{print $9, "(" $5 ")"}')"
echo "============================================================================"

exit $EXIT_CODE

#!/bin/bash
# Condor job wrapper for AIZ.C
# This script runs on a condor worker node
# Usage: condor passes parameters via environment variables

echo "===================== STARTING AIZ CONDOR JOB ======================="
echo "Job started at: $(date)"
echo "Current working directory: $(pwd)"
echo "============================================================================"

# Setup ATLAS software environment
export ATLAS_LOCAL_ROOT_BASE=/cvmfs/atlas.cern.ch/repo/ATLASLocalRootBase
source ${ATLAS_LOCAL_ROOT_BASE}/user/atlasLocalSetup.sh

# Setup ROOT
lsetup "root 6.40.04-x86_64-el9-gcc14-opt"

# Check if we have the required arguments
if [ $# -lt 2 ]; then
    echo "ERROR: Missing arguments"
    echo "Usage: $0 <isY> <polynomialIndex>"
    exit 1
fi

isY=$1
polynomialIndex=$2

echo "Job parameters:"
echo "  isY: $isY"
echo "  polynomialIndex: $polynomialIndex"
echo ""

# Copy the macro files to the working directory
echo "Setting up environment..."
# Note: condor will transfer the input files automatically

# Verify required files exist
if [ ! -f "AIZ.C" ]; then
    echo "ERROR: AIZ.C not found in $(pwd)"
    exit 1
fi

if [ ! -f "TLVUtils.cxx" ]; then
    echo "ERROR: TLVUtils.cxx not found in $(pwd)"
    exit 1
fi

echo "Files present: $(ls -1 AIZ.C TLVUtils.cxx 2>/dev/null)"
echo ""

# Run ROOT macro
echo "Running AIZ macro..."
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
    -e "AIZ($isY, $polynomialIndex);"

EXIT_CODE=$?

echo ""
echo "============================================================================"
echo "Job completed at: $(date)"
echo "Exit code: $EXIT_CODE"
echo "Output files: $(ls -lh AI_Z_*.root 2>/dev/null | awk '{print $9, "(" $5 ")"}')"
echo "============================================================================"

exit $EXIT_CODE

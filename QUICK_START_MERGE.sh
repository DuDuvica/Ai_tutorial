#!/bin/bash
# Quick start: Merge parallel job outputs with bias correction
# Usage: ./QUICK_START_MERGE.sh

set -e

echo "=============================================="
echo "AIZ Merge + Bias Correction Quick Start"
echo "=============================================="
echo ""

# Step 1: Merge files
echo "Step 1: Merging parallel job outputs..."
./merge_aiz_results.sh

echo ""
echo "Step 2: Correcting biased Moment histograms..."
root -l -b -q -e '.L recalculate_moments.C' -e 'recalculate_moments_batch();'

echo ""
echo "=============================================="
echo "✓ Merge and bias correction complete!"
echo "=============================================="
echo ""
echo "Merged files ready in current directory:"
ls -lh AI_Z_Truth*.root | awk '{printf "  %-55s %8s\n", $9, $5}'

echo ""
echo "Next: Verify results"
echo "  root -l -b -q -e 'TFile f(\"AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root\"); f.ls();'"
echo ""

#!/bin/bash
# Test sagitta bias effect on A3 measurement
# Run AIZ.C twice with and without bias, then compare

echo "========================================================================"
echo "Sagitta Bias Test: Testing ±0.4% pT bias effect on A3 measurement"
echo "========================================================================"

# Run ROOT macro
root -l -b << 'ROOTEOF'
gROOT->LoadMacro("AIZ.C");

cout << "\n[1/2] Running without sagitta bias..." << endl;
applySagittaBias = false;
test = false; // run full sample for unbiased case
AIZ(false);

cout << "\n[2/2] Running with +0.4%/-0.4% sagitta bias..." << endl;
applySagittaBias = true;
test = false; // run full sample for biased case
AIZ(false);


cout << "\n[2/2] Running with realistic sagitta bias..." << endl;
applySagittaBias = false;
applyRealisticSagittaBias = true;
test = false; // run full sample for biased case
AIZ(false);

ROOTEOF

echo "========================================================================"
echo "✓ Test complete! Check sagitta_bias_test.pdf"
echo "========================================================================"

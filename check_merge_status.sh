#!/bin/bash
# Diagnostic script: Check which Moment histograms are correctable
# Usage: ./check_merge_status.sh [file.root]

set -e

FILE="${1:-./_OUTPUT/AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root}"

if [ ! -f "$FILE" ]; then
    echo "Error: File not found: $FILE"
    echo "Usage: $0 [file.root]"
    exit 1
fi

echo "=================================================="
echo "Checking merge bias correction status"
echo "File: $FILE"
echo "=================================================="
echo ""

# Check TYPE 1: Polynomial Moment histograms (P0-P7 and all Moment-based objects)
echo "TYPE 1: Polynomial Moment Histograms (P0-P7)"
echo "==========================================="
python3 "$(dirname "$0")/_check_moments.py" "$FILE" "polynomial"

echo ""
echo "TYPE 2: A Coefficient Histograms (A0-A7)"
echo "========================================"
python3 "$(dirname "$0")/_check_moments.py" "$FILE" "a_coeff"

echo ""
echo "TYPE 3: Mean pT Histograms (pT electrons)"
echo "======================================="

root -l -b -q -e "
TFile f(\"$FILE\");

TString pT_hists[] = {\"pT_elec_plus_vs_eta\", \"pT_elec_minus_vs_eta\", \"pT_elec_plus_vs_Y\", \"pT_elec_minus_vs_Y\"};

cout << \"Checking pT histograms:\" << endl;
for (int i = 0; i < 4; i++) {
    TH1D *pT = (TH1D*)f.Get(pT_hists[i]);
    if (!pT) {
        cout << \"  ✗ \" << pT_hists[i] << \" (histogram not found)\" << endl;
        continue;
    }
    
    // Check if it shows ~1111 GeV (biased) or ~30 GeV (correct)
    double bin30_value = pT->GetBinContent(30);
    
    if (bin30_value > 100) {
        cout << \"  ✗ \" << pT_hists[i] << \" (BIASED: bin30=\" << bin30_value << \" GeV, should be ~30)\" << endl;
    } else if (bin30_value > 0) {
        cout << \"  ✓ \" << pT_hists[i] << \" (CORRECT: bin30=\" << bin30_value << \" GeV)\" << endl;
    } else {
        cout << \"  ? \" << pT_hists[i] << \" (empty or zero)\" << endl;
    }
}
" 2>/dev/null

echo ""
echo "=================================================="
echo "Recommendations:"
echo "=================================================="
echo ""
echo "If you see many ✗ Moment histograms (missing companions):"
echo "  → Rerun Condor jobs with UPDATED AIZ.C (lines 1300-1318)"
echo "  → Old AIZ.C didn't output companion histograms"
echo ""
echo "If you see ✗ pT Histograms (BIASED ~1111 GeV):"
echo "  → Rerun Condor jobs with UPDATED AIZ.C (lines 1572-1583)"
echo "  → Old AIZ.C didn't output count histograms"
echo ""
echo "If you see ✓ for all Moment histograms:"
echo "  → Run: ./QUICK_START_MERGE.sh"
echo "  → This will correct all biases automatically"
echo ""
echo "=================================================="

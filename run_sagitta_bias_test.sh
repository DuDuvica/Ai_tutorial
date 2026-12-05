#!/bin/bash

##############################################################################
# run_sagitta_bias_test.sh
# 
# Script to run test_sagitta_bias_simple.C with various input file combinations
# and output prefixes for sagitta bias analysis comparisons.
#
# This script demonstrates:
#   - 2-way comparison (baseline vs fixed bias)
#   - 3-way comparison (baseline vs fixed vs realistic bias)
#   - Custom output prefixes for organizing results
#
# Output files generated:
#   - {prefix}.pdf                      (main comparison: pT distributions, A0, A1, A2, A4)
#   - {prefix}_all_coefficients.pdf     (comprehensive: all A0-A7 angular coefficients)
#   - {prefix}_deltapT.pdf              (ΔpT vs mean pT 2D correlation)
#   - {prefix}_phiCS.pdf                (phiCS angular distribution)
#
##############################################################################

set -e  # Exit on error

echo "=================================================="
echo "Sagitta Bias Test Script"
echo "=================================================="

# Color codes for output
GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
NC='\033[0m'  # No Color

# Example 1: Default behavior (uses built-in default filenames)
echo -e "\n${BLUE}Example 1: Default comparison (uses default filenames)${NC}"
echo "Command:"
echo "  root -l -b -q 'test_sagitta_bias_simple.C()'"
echo ""
echo "Description:"
echo "  - File 1: AI_Z_Truth_Fiducial_testPowheg_pT_NormXsec.root (baseline - no bias)"
echo "  - File 2: AI_Z_Truth_Fiducial_sagittaBias_testPowheg_pT_NormXsec.root (fixed ±0.4%)"
echo "  - Output: sagitta_bias_test.pdf, sagitta_bias_test_deltapT.pdf, sagitta_bias_test_phiCS.pdf"
echo ""
# Uncomment to run:
# root -l -b -q 'test_sagitta_bias_simple.C()'

# Example 2: Two-way comparison with explicit files
echo -e "\n${BLUE}Example 2: Two-way comparison with explicit filenames${NC}"
echo "Command:"
echo "  root -l -b -q \"test_sagitta_bias_simple.C(\\\"AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_pT_NormXsec.root\\\",\\\"AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root\\\")\""
echo ""
echo "Description:"
echo "  - File 1: AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_pT_NormXsec.root (baseline)"
echo "  - File 2: AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root (fixed bias)"
echo "  - Output: sagitta_bias_test.pdf, sagitta_bias_test_deltapT.pdf, sagitta_bias_test_phiCS.pdf"
echo ""
# Uncomment to run:
# root -l -b -q "test_sagitta_bias_simple.C(\"AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_pT_NormXsec.root\",\"AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root\")"

# Example 3: Two-way comparison with custom output prefix
echo -e "\n${BLUE}Example 3: Two-way comparison with custom output prefix${NC}"
echo "Command:"
echo "  root -l -b -q \"test_sagitta_bias_simple.C(\\\"AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_pT_NormXsec.root\\\",\\\"AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root\\\",\\\"\\\",\\\"Zai_finalbinning_2way\\\")\""
echo ""
echo "Description:"
echo "  - File 1: AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_pT_NormXsec.root (baseline)"
echo "  - File 2: AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root (fixed bias)"
echo "  - File 3: (empty - no realistic bias)"
echo "  - Custom prefix: Zai_finalbinning_2way"
echo "  - Output: Zai_finalbinning_2way.pdf, Zai_finalbinning_2way_deltapT.pdf, Zai_finalbinning_2way_phiCS.pdf"
echo ""
# Uncomment to run:
# root -l -b -q "test_sagitta_bias_simple.C(\"AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_pT_NormXsec.root\",\"AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root\",\"\",\"Zai_finalbinning_2way\")"

# Example 4: Three-way comparison with explicit files
echo -e "\n${BLUE}Example 4: Three-way comparison (baseline vs fixed vs realistic)${NC}"
echo "Command:"
echo "  root -l -b -q \"test_sagitta_bias_simple.C(\\\"AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_pT_NormXsec.root\\\",\\\"AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root\\\",\\\"AI_Z_Truth_Fiducial_realisticSagitta_0.100_Zai_finalbinningPowheg_pT_NormXsec.root\\\")\""
echo ""
echo "Description:"
echo "  - File 1: AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_pT_NormXsec.root (baseline - no bias)"
echo "  - File 2: AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root (fixed ±0.4%)"
echo "  - File 3: AI_Z_Truth_Fiducial_realisticSagitta_0.100_Zai_finalbinningPowheg_pT_NormXsec.root (realistic δ_s=0.1 TeV⁻¹)"
echo "  - Output: sagitta_bias_test.pdf, sagitta_bias_test_deltapT.pdf, sagitta_bias_test_phiCS.pdf"
echo ""
# Uncomment to run:
# root -l -b -q "test_sagitta_bias_simple.C(\"AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_pT_NormXsec.root\",\"AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root\",\"AI_Z_Truth_Fiducial_realisticSagitta_0.100_Zai_finalbinningPowheg_pT_NormXsec.root\",\"sagitta_bias_test_vsPT\")"
# root -l -b -q "test_sagitta_bias_simple.C(\"AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_Y_NormXsec.root\",\"AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_Y_NormXsec.root\",\"AI_Z_Truth_Fiducial_realisticSagitta_0.100_Zai_finalbinningPowheg_Y_NormXsec.root\",\"sagitta_bias_test_vsY\")"

# root -l -b -q "test_sagitta_bias_simple.C(\"AI_Z_Truth_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root\",\"AI_Z_Truth_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root\",\"AI_Z_Truth_realisticSagitta_0.100_Zai_finalbinningPowheg_pT_NormXsec.root\",\"sagitta_bias_vspT\")"


# Example 5: Three-way comparison with custom prefix
echo -e "\n${BLUE}Example 5: Three-way comparison with custom output prefix${NC}"
echo "Command:"
echo "  root -l -b -q \"test_sagitta_bias_simple.C(\\\"AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_pT_NormXsec.root\\\",\\\"AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root\\\",\\\"AI_Z_Truth_Fiducial_realisticSagitta_0.100_Zai_finalbinningPowheg_pT_NormXsec.root\\\",\\\"Zai_finalbinning_3way\\\")\""
echo ""
echo "Description:"
echo "  - File 1: AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_pT_NormXsec.root (baseline)"
echo "  - File 2: AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root (fixed ±0.4%)"
echo "  - File 3: AI_Z_Truth_Fiducial_realisticSagitta_0.100_Zai_finalbinningPowheg_pT_NormXsec.root (realistic δ_s=0.1)"
echo "  - Custom prefix: Zai_finalbinning_3way"
echo "  - Output: Zai_finalbinning_3way.pdf, Zai_finalbinning_3way_deltapT.pdf, Zai_finalbinning_3way_phiCS.pdf"
echo ""
# Uncomment to run:
# root -l -b -q "test_sagitta_bias_simple.C(\"AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_pT_NormXsec.root\",\"AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root\",\"AI_Z_Truth_Fiducial_realisticSagitta_0.100_Zai_finalbinningPowheg_pT_NormXsec.root\",\"Zai_finalbinning_3way\")"

# Example 6: Different realistic bias value
echo -e "\n${BLUE}Example 6: Three-way comparison with realistic δ_s=0.4 TeV⁻¹${NC}"
echo "Command:"
echo "  root -l -b -q \"test_sagitta_bias_simple.C(\\\"AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_pT_NormXsec.root\\\",\\\"AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root\\\",\\\"AI_Z_Truth_Fiducial_realisticSagitta_0.400_Zai_finalbinningPowheg_pT_NormXsec.root\\\",\\\"Zai_finalbinning_realistic_0p4\\\")\""
echo ""
echo "Description:"
echo "  - File 1: AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_pT_NormXsec.root (baseline)"
echo "  - File 2: AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root (fixed ±0.4%)"
echo "  - File 3: AI_Z_Truth_Fiducial_realisticSagitta_0.400_Zai_finalbinningPowheg_pT_NormXsec.root (realistic δ_s=0.4 TeV⁻¹)"
echo "  - Custom prefix: Zai_finalbinning_realistic_0p4"
echo "  - Output: Zai_finalbinning_realistic_0p4.pdf, Zai_finalbinning_realistic_0p4_deltapT.pdf, Zai_finalbinning_realistic_0p4_phiCS.pdf"
echo ""
# Uncomment to run:
# root -l -b -q "test_sagitta_bias_simple.C(\"AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_pT_NormXsec.root\",\"AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root\",\"AI_Z_Truth_Fiducial_realisticSagitta_0.400_Zai_finalbinningPowheg_pT_NormXsec.root\",\"Zai_finalbinning_realistic_0p4\")"

# Example 7: Loop over multiple realistic bias values
echo -e "\n${BLUE}Example 7: Loop over multiple realistic bias values${NC}"
echo "Script:"
echo "  for DELTA_S in 0.018 0.100 0.400; do"
echo "    root -l -b -q \"test_sagitta_bias_simple.C("
echo "      \\\"AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_pT_NormXsec.root\\\","
echo "      \\\"AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root\\\","
echo "      \\\"AI_Z_Truth_Fiducial_realisticSagitta_\${DELTA_S}_Zai_finalbinningPowheg_pT_NormXsec.root\\\","
echo "      \\\"Zai_finalbinning_realistic_\${DELTA_S}\\\"\""
echo "    )\""
echo "  done"
echo ""
echo "Description:"
echo "  Runs three-way comparison for each realistic bias value: 0.018, 0.1, 0.4 TeV⁻¹"
echo "  Outputs:"
echo "    - Zai_finalbinning_realistic_0.018.pdf (and _deltapT, _phiCS)"
echo "    - Zai_finalbinning_realistic_0.100.pdf (and _deltapT, _phiCS)"
echo "    - Zai_finalbinning_realistic_0.400.pdf (and _deltapT, _phiCS)"
echo ""
# Uncomment to run:
# for DELTA_S in 0.018 0.100 0.400; do
#   root -l -b -q "test_sagitta_bias_simple.C(\"AI_Z_Truth_Fiducial_Zai_finalbinningPowheg_pT_NormXsec.root\",\"AI_Z_Truth_Fiducial_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root\",\"AI_Z_Truth_Fiducial_realisticSagitta_${DELTA_S}_Zai_finalbinningPowheg_pT_NormXsec.root\",\"Zai_finalbinning_realistic_${DELTA_S}\")"
# done

echo -e "\n${GREEN}=================================================="
echo "Instructions:"
echo "=================================================="
echo "1. Edit this script and uncomment the 'Uncomment to run:' lines for the example you want to execute"
echo "2. Make sure the input ROOT files exist in the current directory"
echo "3. Run the script: bash run_sagitta_bias_test.sh"
echo ""
echo "Or copy & paste individual commands directly into the terminal"
echo -e "${NC}"

echo -e "\n${YELLOW}File Naming Convention:${NC}"
echo "  Baseline (no bias):        AI_Z_Truth_Fiducial_<tag>_testPowheg_pT_NormXsec.root"
echo "  Fixed ±0.4% bias:          AI_Z_Truth_Fiducial_sagittaBias_<tag>_testPowheg_pT_NormXsec.root"
echo "  Realistic δ_s dependent:   AI_Z_Truth_Fiducial_realisticSagitta_<value>_<tag>_testPowheg_pT_NormXsec.root"
echo ""
echo "Common tags: Zai_finalbinning, testPowheg, etc."
echo ""

echo -e "\n${YELLOW}Output Description:${NC}"
echo "  {prefix}.pdf                  - Main 8-panel comparison (pT distributions, A0, A1, A2, A4)"
echo "  {prefix}_all_coefficients.pdf - Comprehensive 8-panel view of all A0-A7 angular coefficients"
echo "  {prefix}_deltapT.pdf          - 2D/1D correlation of ΔpT vs mean pT (shows pT-dependence of bias)"
echo "  {prefix}_phiCS.pdf            - Azimuthal angle distribution comparison (phiCS)"
echo ""

echo "=================================================="

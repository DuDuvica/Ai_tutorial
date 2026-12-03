#!/usr/bin/env python
"""
Plot charge-separated pT histograms and compare with A3 coefficient
to investigate potential sagitta bias effects on A3 measurements.

Usage:
    python plot_pT_sagitta_analysis.py <root_file> [output_prefix]

This script reads histograms created by AIZ.C (with charge-separated pT tracking
enabled) and produces comparison plots showing:
  1. Mean pT(e+) vs |y(Z)|
  2. Mean pT(e-) vs |y(Z)|
  3. ΔpT(y) = ⟨pT(e+)⟩ - ⟨pT(e-)⟩ vs |y(Z)| (overlaid with A3)
  4. Similar plots vs η
"""

import ROOT
import sys
import os

ROOT.gROOT.SetBatch(True)
ROOT.gStyle.SetOptStat(0)


def setup_histogram_style(hist, color=1, marker_style=20, line_width=2):
    """Apply consistent styling to histogram."""
    hist.SetLineColor(color)
    hist.SetMarkerColor(color)
    hist.SetMarkerStyle(marker_style)
    hist.SetMarkerSize(0.8)
    hist.SetLineWidth(line_width)


def plot_pT_sagitta_analysis(root_file, output_prefix="sagitta_analysis"):
    """
    Create sagitta bias analysis plots from charge-separated pT histograms.
    
    Args:
        root_file (str): Path to ROOT file with AIZ.C output
        output_prefix (str): Prefix for output PDF filenames
    """
    try:
        f = ROOT.TFile.Open(root_file, "READ")
        if not f or f.IsZombie():
            print(f"ERROR: Cannot open {root_file}")
            return False
        
        # Retrieve histograms
        h_pT_plus_Y = f.Get("pT_elec_plus_vs_Y")
        h_pT_minus_Y = f.Get("pT_elec_minus_vs_Y")
        h_pT_diff_Y = f.Get("pT_diff_vs_Y")
        h_A3 = f.Get("A3")
        
        h_pT_plus_eta = f.Get("pT_elec_plus_vs_eta")
        h_pT_minus_eta = f.Get("pT_elec_minus_vs_eta")
        h_pT_diff_eta = f.Get("pT_diff_vs_eta")
        
        if not h_pT_plus_Y or not h_A3:
            print("ERROR: Required histograms not found in ROOT file")
            print("  Make sure AIZ.C was run with the updated charge-separated pT tracking enabled")
            f.Close()
            return False
        
        # Note: pT histograms are already normalized to means in AIZ.C
        # (they were divided by count histograms before being written to ROOT file)
        
        print("\n" + "="*70)
        print("CHARGE-SEPARATED pT SAGITTA BIAS ANALYSIS")
        print("="*70)
        
        # === Plot 1: pT(e+) and pT(e-) vs |y(Z)| with overlay ===
        canvas1 = ROOT.TCanvas("c_pT_comparison_Y", "pT(e+) vs pT(e-) vs |y(Z)|", 1200, 500)
        canvas1.Divide(2, 1)
        
        canvas1.cd(1)
        ROOT.gPad.SetGrid(1, 1)
        ROOT.gPad.SetLeftMargin(0.12)  # Increase left margin for pT labels
        h_pT_plus_Y.SetTitle("Mean pT vs |y(Z)| - Overlay")
        h_pT_plus_Y.GetYaxis().SetTitle("Mean p_{T} [GeV]")
        h_pT_plus_Y.GetYaxis().SetLabelSize(0.04)
        h_pT_plus_Y.GetYaxis().SetTitleSize(0.04)
        h_pT_plus_Y.GetYaxis().SetTitleOffset(1.1)
        setup_histogram_style(h_pT_plus_Y, ROOT.kBlue + 1, 20)
        setup_histogram_style(h_pT_minus_Y, ROOT.kRed + 1, 22)
        
        h_pT_plus_Y.Draw("PE")
        h_pT_minus_Y.Draw("PE SAME")
        
        legend1 = ROOT.TLegend(0.65, 0.75, 0.95, 0.95)
        legend1.AddEntry(h_pT_plus_Y, "Mean p_{T}(e^{+})", "PE")
        legend1.AddEntry(h_pT_minus_Y, "Mean p_{T}(e^{-})", "PE")
        legend1.Draw()
        
        # === Plot 2: ΔpT vs |y(Z)| overlaid with A3 (dual axis) ===
        canvas1.cd(2)
        ROOT.gPad.SetGrid(1, 1)
        ROOT.gPad.SetRightMargin(0.18)  # Increase right margin further for A3 axis label
        ROOT.gPad.SetLeftMargin(0.12)   # Consistent left margin
        
        # Create dual-axis plot: pT_diff on left, A3 on right
        h_pT_diff_Y.SetTitle("Charge-separated pT difference and A3 vs |y(Z)|")
        h_pT_diff_Y.GetYaxis().SetTitle("#Delta p_{T} = <p_{T}(e^{+})> - <p_{T}(e^{-})> [GeV]")
        h_pT_diff_Y.GetYaxis().SetLabelSize(0.04)
        h_pT_diff_Y.GetYaxis().SetTitleSize(0.04)
        h_pT_diff_Y.GetYaxis().SetTitleOffset(1.1)
        setup_histogram_style(h_pT_diff_Y, ROOT.kGreen + 2, 20)
        h_pT_diff_Y.Draw("PE")
        
        # Clone A3 for right-axis overlay
        h_A3_clone = h_A3.Clone("A3_clone_Y")
        setup_histogram_style(h_A3_clone, ROOT.kViolet, 23)
        
        # Get A3 statistics for proper axis scaling
        y_min_pT = h_pT_diff_Y.GetMinimum()
        y_max_pT = h_pT_diff_Y.GetMaximum()
        
        # Find actual A3 range (non-zero values)
        y_min_A3 = h_A3_clone.GetMinimum()
        y_max_A3 = h_A3_clone.GetMaximum()
        
        # Make both ranges symmetric around 0 for proper zero alignment
        # This ensures the visual zero points match on both axes
        pT_range = max(abs(y_min_pT), abs(y_max_pT))
        A3_range = max(abs(y_min_A3), abs(y_max_A3))
        
        y_min_pT_sym = -pT_range
        y_max_pT_sym = +pT_range
        y_min_A3_sym = -A3_range
        y_max_A3_sym = +A3_range
        
        # Set the pT axis to symmetric range
        h_pT_diff_Y.GetYaxis().SetRangeUser(y_min_pT_sym, y_max_pT_sym)
        
        # Create right-axis with proper A3 range using user coordinates
        ax_right = ROOT.TGaxis(h_pT_diff_Y.GetXaxis().GetXmax(),
                               y_min_pT_sym,
                               h_pT_diff_Y.GetXaxis().GetXmax(),
                               y_max_pT_sym,
                               y_min_A3_sym,
                               y_max_A3_sym,
                               510, "+L")
        ax_right.SetTitle("A_{3}")
        ax_right.SetLabelColor(ROOT.kViolet)
        ax_right.SetTitleColor(ROOT.kViolet)
        ax_right.SetTitleFont(42)
        ax_right.SetLabelFont(42)
        ax_right.SetTitleSize(0.050)
        ax_right.SetLabelSize(0.050)
        ax_right.SetTitleOffset(1.5)
        ax_right.SetLineColor(ROOT.kViolet)
        ax_right.SetLineWidth(2)
        ax_right.SetTickSize(0.04)
        ax_right.SetGridLength(0)  # No grid on right axis
        
        # Draw A3 on the same canvas with symmetric scaling
        h_A3_scaled = h_A3_clone.Clone("A3_scaled")
        
        # Scale A3 to match pT axis range (preserving zero alignment)
        for b in range(1, h_A3_scaled.GetNbinsX() + 1):
            val_A3 = h_A3_scaled.GetBinContent(b)
            if A3_range != 0:
                # Map A3 value from [-A3_range, +A3_range] to [-pT_range, +pT_range]
                val_scaled = val_A3 * (pT_range / A3_range)
            else:
                val_scaled = val_A3
            h_A3_scaled.SetBinContent(b, val_scaled)
        
        h_A3_scaled.Draw("PE SAME")
        ax_right.Draw()
        
        legend2 = ROOT.TLegend(0.60, 0.78, 0.95, 0.95)
        legend2.AddEntry(h_pT_diff_Y, "#Delta p_{T} =  <p_{T}(e^{+})> - <p_{T}(e^{-})>", "PE")
        legend2.AddEntry(h_A3_scaled, "A_{3} (scaled to pT axis)", "PE")
        legend2.SetTextSize(0.020)
        legend2.Draw()
              
        canvas1.SaveAs(f"{output_prefix}_pT_A3_vs_Y.pdf")
        print(f"Saved: {output_prefix}_pT_A3_vs_Y.pdf")
        
        # === Plot 3: pT vs η ===
        canvas2 = ROOT.TCanvas("c_pT_vs_eta", "pT(e+) vs pT(e-) vs η", 1200, 500)
        canvas2.Divide(2, 1)
        
        canvas2.cd(1)
        ROOT.gPad.SetGrid(1, 1)
        ROOT.gPad.SetLeftMargin(0.12)  # Increase left margin for pT(e+/-) labels
        h_pT_plus_eta.SetTitle("Mean pT vs #eta - Overlay")
        h_pT_plus_eta.GetYaxis().SetTitle("Mean p_{T} [GeV]")
        h_pT_plus_eta.GetYaxis().SetLabelSize(0.04)
        h_pT_plus_eta.GetYaxis().SetTitleSize(0.04)
        h_pT_plus_eta.GetYaxis().SetTitleOffset(1.1)
        setup_histogram_style(h_pT_plus_eta, ROOT.kBlue + 1, 20)
        setup_histogram_style(h_pT_minus_eta, ROOT.kRed + 1, 22)
        
        h_pT_plus_eta.Draw("PE")
        h_pT_minus_eta.Draw("PE SAME")
        
        legend3 = ROOT.TLegend(0.65, 0.75, 0.95, 0.95)
        legend3.AddEntry(h_pT_plus_eta, "Mean p_{T}(e^{+})", "PE")
        legend3.AddEntry(h_pT_minus_eta, "Mean p_{T}(e^{-})", "PE")
        legend3.Draw()
        
        # === Plot 4: ΔpT vs |η| ===
        canvas2.cd(2)
        ROOT.gPad.SetGrid(1, 1)
        ROOT.gPad.SetRightMargin(0.15)  # Increase right margin for label visibility
        
        h_pT_diff_eta.SetTitle("#Delta p_{T} vs |#eta|")
        h_pT_diff_eta.GetYaxis().SetTitle("#Delta p_{T} [GeV]")
        h_pT_diff_eta.GetYaxis().SetLabelSize(0.04)
        h_pT_diff_eta.GetYaxis().SetTitleSize(0.04)
        h_pT_diff_eta.GetYaxis().SetTitleOffset(1.1)
        setup_histogram_style(h_pT_diff_eta, ROOT.kGreen + 2, 20)
        h_pT_diff_eta.Draw("PE")
        
        canvas2.SaveAs(f"{output_prefix}_pT_vs_eta.pdf")
        print(f"Saved: {output_prefix}_pT_vs_eta.pdf")
        
        # === Print summary statistics ===
        print("\n" + "="*70)
        print("SUMMARY STATISTICS")
        print("="*70)
        
        print("\nMean pT(e+) vs |y(Z)|:")
        for b in range(1, h_pT_plus_Y.GetNbinsX() + 1):
            y_low = h_pT_plus_Y.GetXaxis().GetBinLowEdge(b)
            y_high = h_pT_plus_Y.GetXaxis().GetBinUpEdge(b)
            pt_plus = h_pT_plus_Y.GetBinContent(b)
            if pt_plus != 0:
                print(f"  |y| ∈ [{y_low:.2f}, {y_high:.2f}]: ⟨pT(e+)⟩ = {pt_plus:.4f} GeV")
        
        print("\nMean pT(e-) vs |y(Z)|:")
        for b in range(1, h_pT_minus_Y.GetNbinsX() + 1):
            y_low = h_pT_minus_Y.GetXaxis().GetBinLowEdge(b)
            y_high = h_pT_minus_Y.GetXaxis().GetBinUpEdge(b)
            pt_minus = h_pT_minus_Y.GetBinContent(b)
            if pt_minus != 0:
                print(f"  |y| ∈ [{y_low:.2f}, {y_high:.2f}]: ⟨pT(e-)⟩ = {pt_minus:.4f} GeV")
        
        print("\nΔpT = ⟨pT(e+)⟩ - ⟨pT(e-)⟩ vs |y(Z)|:")
        for b in range(1, h_pT_diff_Y.GetNbinsX() + 1):
            y_low = h_pT_diff_Y.GetXaxis().GetBinLowEdge(b)
            y_high = h_pT_diff_Y.GetXaxis().GetBinUpEdge(b)
            pt_plus = h_pT_plus_Y.GetBinContent(b)
            pt_minus = h_pT_minus_Y.GetBinContent(b)
            if pt_plus != 0 or pt_minus != 0:
                delta_pt = pt_plus - pt_minus
                a3_val = h_A3.GetBinContent(b)
                print(f"  |y| ∈ [{y_low:.2f}, {y_high:.2f}]: ΔpT = {delta_pt:+.4f} GeV, A3 = {a3_val:.4f}")
        
        print("\n" + "="*70)
        print("INTERPRETATION")
        print("="*70)
        print("""
If ΔpT shows a systematic trend with rapidity that correlates with A3 structure:
  → This suggests potential sagitta bias affecting the A3 measurement
  → Positive/negative leptons have different pT biases from detector effects
  → Consider applying sagitta corrections to improve A3 precision

If ΔpT is consistent with zero or shows no correlation with A3:
  → Detector effects on pT are symmetric between charges
  → A3 measurement is robust against sagitta-type biases
  → Focus on other systematic uncertainties
""")
        
        f.Close()
        return True
        
    except Exception as e:
        print(f"ERROR: {e}")
        import traceback
        traceback.print_exc()
        return False


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)
    
    root_file = sys.argv[1]
    output_prefix = sys.argv[2] if len(sys.argv) > 2 else os.path.splitext(os.path.basename(root_file))[0]
    
    success = plot_pT_sagitta_analysis(root_file, output_prefix)
    sys.exit(0 if success else 1)

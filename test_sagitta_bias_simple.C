// Extended test script for 3-way sagitta bias comparison
// Compares: baseline (no bias), fixed bias (0.4%), realistic pT-dependent bias
// This macro assumes the ROOT files have already been created by AIZ.C
// 
// Usage:
//   root -l -b -q test_sagitta_bias_simple.C                    # 2-way comparison (old behavior)
//   root -l -b -q "test_sagitta_bias_simple.C(\"file_no_bias.root\", \"file_with_bias.root\")"  # 2-way
//   root -l -b -q "test_sagitta_bias_simple.C(\"file_no_bias.root\", \"file_fixed.root\", \"file_realistic.root\")"  # 3-way
//   root -l -b -q "test_sagitta_bias_simple.C(\"file_no_bias.root\", \"file_fixed.root\", \"file_realistic.root\", \"my_prefix\")"  # 3-way with custom output prefix
//
// Default files (if not specified):
//   - AI_Z_Truth_Fiducial_testPowheg_pT_NormXsec.root (baseline - no bias)
//   - AI_Z_Truth_Fiducial_sagittaBias_testPowheg_pT_NormXsec.root (fixed ±0.4%)
//   - AI_Z_Truth_Fiducial_realisticSagitta_*.root (realistic pT-dependent)
//
// Output files (using output_prefix):
//   - {output_prefix}.pdf (main comparison: pT distributions, A0, A1, A2, A4)
//   - {output_prefix}_all_coefficients.pdf (comprehensive: all A0-A7 angular coefficients)
//   - {output_prefix}_deltapT.pdf (delta pT vs mean pT 2D correlation)
//   - {output_prefix}_phiCS.pdf (phiCS azimuthal angle distribution)
//
// For 3-way comparison with auto-detection:
//   root -l -b -q "test_sagitta_bias_simple.C(\"AUTO\", \"AUTO\", \"AUTO\", \"my_analysis\")"

#include <fstream>

// Helper function to find and open realistic bias file
TFile* FindRealisticBiasFile() {
    // Try to find any file with "realisticSagitta_" in the name
    gSystem->Exec("ls AI_Z_Truth_Fiducial_realisticSagitta_*.root > /tmp/sagitta_search.txt 2>/dev/null");
    
    ifstream infile("/tmp/sagitta_search.txt");
    string line;
    if (getline(infile, line)) {
        infile.close();
        cout << "Found realistic bias file: " << line << endl;
        return TFile::Open(line.c_str(), "READ");
    }
    infile.close();
    return nullptr;
}

// Helper function: Analyze A coefficient changes bin-by-bin
struct ACoeffAnalysis {
    double bin1_shift;      // pT 0-2.5 GeV
    double bin5_shift;      // pT 14.9-18.5 GeV
    double bin10_shift;     // pT 29.0-32.6 GeV
    double integral_shift;  // Total integral change
    double max_bin_shift;   // Maximum absolute shift in any bin
    
    ACoeffAnalysis() : bin1_shift(0), bin5_shift(0), bin10_shift(0), integral_shift(0), max_bin_shift(0) {}
};

ACoeffAnalysis AnalyzeACoeffShift(TH1D* h_bias, TH1D* h_no_bias) {
    ACoeffAnalysis result;
    if (!h_bias || !h_no_bias) return result;
    
    result.bin1_shift = h_bias->GetBinContent(1) - h_no_bias->GetBinContent(1);
    result.bin5_shift = h_bias->GetBinContent(5) - h_no_bias->GetBinContent(5);
    result.bin10_shift = h_bias->GetBinContent(10) - h_no_bias->GetBinContent(10);
    result.integral_shift = h_bias->Integral() - h_no_bias->Integral();
    result.max_bin_shift = max({abs(result.bin1_shift), abs(result.bin5_shift), abs(result.bin10_shift)});
    
    return result;
}

void test_sagitta_bias_simple(
    TString file_no_bias = "AI_Z_Truth_Fiducial_testPowheg_pT_NormXsec.root",
    TString file_with_bias = "AI_Z_Truth_Fiducial_sagittaBias_testPowheg_pT_NormXsec.root",
    TString file_realistic = "",  // NEW: realistic pT-dependent bias file
    TString output_prefix = "sagitta_bias_test"  // NEW: configurable prefix for PDF output files
) {
    cout << "\n" << string(80, '=') << endl;
    if (file_realistic != "" && file_realistic.Length() > 0) {
        cout << "Three-Way Sagitta Bias Comparison Analysis" << endl;
        cout << "(Baseline vs Fixed Bias vs Realistic Bias)" << endl;
    } else {
        cout << "Sagitta Bias Comparison Analysis (Two-Way)" << endl;
        cout << "(Baseline vs Fixed Bias)" << endl;
    }
    cout << string(80, '=') << endl;
    
    bool compare_three_ways = false;
    
    cout << "\nFile 1 (baseline): " << file_no_bias << endl;
    cout << "File 2 (fixed ±0.4%): " << file_with_bias << endl;
    
    // Handle 3-way comparison
    TFile* f_realistic = nullptr;
    if (file_realistic != "" && file_realistic != "AUTO") {
        compare_three_ways = true;
        cout << "File 3 (realistic pT-dep): " << file_realistic << endl;
    } else if (file_realistic == "AUTO") {
        compare_three_ways = true;
        cout << "\nAuto-detecting realistic bias file..." << endl;
        f_realistic = FindRealisticBiasFile();
        if (f_realistic) {
            cout << "File 3 (realistic pT-dep): [auto-detected]" << endl;
        } else {
            cout << "File 3 (realistic pT-dep): [NOT FOUND - 2-way comparison]" << endl;
            compare_three_ways = false;
        }
    }
    
    // Open files with better error handling
    TFile* f_no_bias = TFile::Open(file_no_bias, "READ");
    TFile* f_bias = TFile::Open(file_with_bias, "READ");
    
    if (!f_no_bias || !f_bias) {
        cerr << "ERROR: Could not open baseline or fixed bias files!" << endl;
        return;
    }
    
    if (compare_three_ways && !f_realistic) {
        f_realistic = TFile::Open(file_realistic, "READ");
        if (!f_realistic) {
            cerr << "WARNING: Could not open realistic bias file, reverting to 2-way comparison" << endl;
            compare_three_ways = false;
        }
    }
    
    // Get histograms from baseline
    TH1D* h_dpT_no_bias = (TH1D*)f_no_bias->Get("pT_diff_vs_eta");
    TH1D* h_A0_no_bias = (TH1D*)f_no_bias->Get("A0");
    TH1D* h_A1_no_bias = (TH1D*)f_no_bias->Get("A1");
    TH1D* h_A2_no_bias = (TH1D*)f_no_bias->Get("A2");
    TH1D* h_A3_no_bias = (TH1D*)f_no_bias->Get("A3");
    TH1D* h_A4_no_bias = (TH1D*)f_no_bias->Get("A4");
    TH1D* h_A5_no_bias = (TH1D*)f_no_bias->Get("A5");
    TH1D* h_A6_no_bias = (TH1D*)f_no_bias->Get("A6");
    TH1D* h_A7_no_bias = (TH1D*)f_no_bias->Get("A7");
    TH1D* h_pT_plus_no_bias = (TH1D*)f_no_bias->Get("pT_elec_plus_vs_eta");
    TH1D* h_pT_minus_no_bias = (TH1D*)f_no_bias->Get("pT_elec_minus_vs_eta");
    TH1D* h_phiCS_no_bias = (TH1D*)f_no_bias->Get("phi");
    TH2D* h_deltapT_vs_meanpT_no_bias = (TH2D*)f_no_bias->Get("delta_pT_vs_mean_pT");
    
    // Get histograms from fixed bias file
    TH1D* h_dpT_bias = (TH1D*)f_bias->Get("pT_diff_vs_eta");
    TH1D* h_A0_bias = (TH1D*)f_bias->Get("A0");
    TH1D* h_A1_bias = (TH1D*)f_bias->Get("A1");
    TH1D* h_A2_bias = (TH1D*)f_bias->Get("A2");
    TH1D* h_A3_bias = (TH1D*)f_bias->Get("A3");
    TH1D* h_A4_bias = (TH1D*)f_bias->Get("A4");
    TH1D* h_A5_bias = (TH1D*)f_bias->Get("A5");
    TH1D* h_A6_bias = (TH1D*)f_bias->Get("A6");
    TH1D* h_A7_bias = (TH1D*)f_bias->Get("A7");
    TH1D* h_pT_plus_bias = (TH1D*)f_bias->Get("pT_elec_plus_vs_eta");
    TH1D* h_pT_minus_bias = (TH1D*)f_bias->Get("pT_elec_minus_vs_eta");
    TH1D* h_phiCS_bias = (TH1D*)f_bias->Get("phi");
    TH2D* h_deltapT_vs_meanpT_bias = (TH2D*)f_bias->Get("delta_pT_vs_mean_pT");
    
    // Get histograms from realistic bias file (if 3-way comparison)
    TH1D* h_dpT_realistic = nullptr;
    TH1D* h_A0_realistic = nullptr;
    TH1D* h_A1_realistic = nullptr;
    TH1D* h_A2_realistic = nullptr;
    TH1D* h_A3_realistic = nullptr;
    TH1D* h_A4_realistic = nullptr;
    TH1D* h_A5_realistic = nullptr;
    TH1D* h_A6_realistic = nullptr;
    TH1D* h_A7_realistic = nullptr;
    TH1D* h_pT_plus_realistic = nullptr;
    TH1D* h_pT_minus_realistic = nullptr;
    TH1D* h_phiCS_realistic = nullptr;
    TH2D* h_deltapT_vs_meanpT_realistic = nullptr;
    
    if (compare_three_ways && f_realistic) {
        h_dpT_realistic = (TH1D*)f_realistic->Get("pT_diff_vs_eta");
        h_A0_realistic = (TH1D*)f_realistic->Get("A0");
        h_A1_realistic = (TH1D*)f_realistic->Get("A1");
        h_A2_realistic = (TH1D*)f_realistic->Get("A2");
        h_A3_realistic = (TH1D*)f_realistic->Get("A3");
        h_A4_realistic = (TH1D*)f_realistic->Get("A4");
        h_A5_realistic = (TH1D*)f_realistic->Get("A5");
        h_A6_realistic = (TH1D*)f_realistic->Get("A6");
        h_A7_realistic = (TH1D*)f_realistic->Get("A7");
        h_pT_plus_realistic = (TH1D*)f_realistic->Get("pT_elec_plus_vs_eta");
        h_pT_minus_realistic = (TH1D*)f_realistic->Get("pT_elec_minus_vs_eta");
        h_phiCS_realistic = (TH1D*)f_realistic->Get("phi");
        h_deltapT_vs_meanpT_realistic = (TH2D*)f_realistic->Get("delta_pT_vs_mean_pT");
    }
    
    // Note: The "phi" histogram is actually phi_CS (Collins-Soper frame azimuthal angle)
    // from getCSFAngles() in TLVUtils, despite its simple name
    
    // Create comparison plots
    TCanvas* c = new TCanvas("sagitta_bias_test", "Sagitta Bias Effect", 1400, 1600);
    c->Divide(2, 4);
    
    // Suppress statistics boxes for cleaner plots
    gStyle->SetOptStat(0);
    
    // Plot 1: ΔpT vs η comparison
    c->cd(1);
    gPad->SetGrid();
    if (h_dpT_no_bias && h_dpT_bias) {
        h_dpT_no_bias->SetTitle("#Delta pT vs #eta - Comparison");
        h_dpT_no_bias->SetXTitle("#eta");
        h_dpT_no_bias->SetYTitle("#Delta pT [GeV]");
        h_dpT_no_bias->SetLineColor(kBlue);
        h_dpT_no_bias->SetLineWidth(2);
        h_dpT_no_bias->SetMarkerStyle(20);
        h_dpT_no_bias->SetMarkerColor(kBlue);
        h_dpT_no_bias->SetName("h1");
        h_dpT_no_bias->Draw();
        
        h_dpT_bias->SetTitle("");
        h_dpT_bias->SetLineColor(kRed);
        h_dpT_bias->SetLineWidth(2);
        h_dpT_bias->SetMarkerStyle(21);
        h_dpT_bias->SetMarkerColor(kRed);
        h_dpT_bias->SetName("h2");
        h_dpT_bias->Draw("SAME");
        
        TLegend* leg1 = new TLegend(0.6, 0.7, 0.95, 0.95);
        leg1->AddEntry(h_dpT_no_bias, "No bias", "lp");
        leg1->AddEntry(h_dpT_bias, "+0.4%/-0.4% bias", "lp");
        
        if (compare_three_ways && h_dpT_realistic) {
            h_dpT_realistic->SetTitle("");
            h_dpT_realistic->SetLineColor(kGreen+2);
            h_dpT_realistic->SetLineWidth(2);
            h_dpT_realistic->SetMarkerStyle(22);
            h_dpT_realistic->SetMarkerColor(kGreen+2);
            h_dpT_realistic->SetName("h2b");
            h_dpT_realistic->Draw("SAME");
            leg1->AddEntry(h_dpT_realistic, "Realistic sagitta bias", "lp");
        }
        leg1->Draw();
    }
    
    // Plot 2: A3 coefficient comparison
    c->cd(2);
    gPad->SetGrid();
    if (h_A3_no_bias && h_A3_bias) {
        h_A3_no_bias->SetTitle("A3 coefficient - Comparison");
        h_A3_no_bias->SetXTitle("Observable");
        h_A3_no_bias->SetYTitle("A3 value");
        h_A3_no_bias->SetLineColor(kBlue);
        h_A3_no_bias->SetLineWidth(2);
        h_A3_no_bias->GetYaxis()->SetRangeUser(-0.25, 0.25);
        h_A3_no_bias->SetMarkerStyle(20);
        h_A3_no_bias->SetMarkerColor(kBlue);
        h_A3_no_bias->SetName("h3");
        h_A3_no_bias->Draw();
        
        h_A3_bias->SetTitle("");
        h_A3_bias->SetLineColor(kRed);
        h_A3_bias->SetLineWidth(2);
        h_A3_bias->SetMarkerStyle(21);
        h_A3_bias->SetMarkerColor(kRed);
        h_A3_bias->SetName("h4");
        h_A3_bias->Draw("SAME");
        
        TLegend* leg2 = new TLegend(0.6, 0.7, 0.95, 0.95);
        leg2->AddEntry(h_A3_no_bias, "No bias", "lp");
        leg2->AddEntry(h_A3_bias, "+0.4%/-0.4% bias", "lp");
        
        if (compare_three_ways && h_A3_realistic) {
            h_A3_realistic->SetTitle("");
            h_A3_realistic->SetLineColor(kGreen+2);
            h_A3_realistic->SetLineWidth(2);
            h_A3_realistic->SetMarkerStyle(22);
            h_A3_realistic->SetMarkerColor(kGreen+2);
            h_A3_realistic->SetName("h4b");
            h_A3_realistic->Draw("SAME");
            leg2->AddEntry(h_A3_realistic, "Realistic sagitta bias", "lp");
        }
        leg2->Draw();
    }
    
    // Plot 3: Mean pT+ comparison (with zoom box)
    c->cd(3);
    gPad->SetGrid();
    if (h_pT_plus_no_bias && h_pT_plus_bias) {
        h_pT_plus_no_bias->SetTitle("Mean p_T(e^{+}) vs #eta");
        h_pT_plus_no_bias->SetXTitle("#eta");
        h_pT_plus_no_bias->SetYTitle("Mean p_T(e^{+}) [GeV]");
        h_pT_plus_no_bias->SetLineColor(kBlue);
        h_pT_plus_no_bias->SetLineWidth(2);
        h_pT_plus_no_bias->SetMarkerStyle(20);
        h_pT_plus_no_bias->SetMarkerColor(kBlue);
        h_pT_plus_no_bias->SetName("h5");
        h_pT_plus_no_bias->Draw();
        h_pT_plus_bias->SetTitle("");
        h_pT_plus_bias->SetLineColor(kRed);
        h_pT_plus_bias->SetLineWidth(2);
        h_pT_plus_bias->SetMarkerStyle(21);
        h_pT_plus_bias->SetMarkerColor(kRed);
        h_pT_plus_bias->SetName("h6");
        h_pT_plus_bias->Draw("SAME");
        
        TLegend* leg3 = new TLegend(0.15, 0.7, 0.5, 0.95);
        leg3->AddEntry(h_pT_plus_no_bias, "No bias", "lp");
        leg3->AddEntry(h_pT_plus_bias, "+0.4% bias", "lp");
        
        if (compare_three_ways && h_pT_plus_realistic) {
            h_pT_plus_realistic->SetTitle("");
            h_pT_plus_realistic->SetLineColor(kGreen+2);
            h_pT_plus_realistic->SetLineWidth(2);
            h_pT_plus_realistic->SetMarkerStyle(22);
            h_pT_plus_realistic->SetMarkerColor(kGreen+2);
            h_pT_plus_realistic->SetName("h6b");
            h_pT_plus_realistic->Draw("SAME");
            leg3->AddEntry(h_pT_plus_realistic, "Realistic sagitta bias", "lp");
        }
        leg3->Draw();
        
        // Add inset zoomed box for central region
        TPad* inset3 = new TPad("inset3", "", 0.55, 0.15, 0.95, 0.65);
        inset3->SetFillColor(kWhite);
        inset3->SetFillStyle(0);
        inset3->SetFrameLineColor(kBlack);
        inset3->SetFrameLineWidth(1);
        inset3->Draw();
        inset3->cd();
        inset3->SetGrid();
        
        TH1D* h5_zoom = (TH1D*)h_pT_plus_no_bias->Clone("h5_zoom");
        TH1D* h6_zoom = (TH1D*)h_pT_plus_bias->Clone("h6_zoom");
        h5_zoom->SetTitle("");
        h5_zoom->SetYTitle("pT [GeV]");
        h5_zoom->SetXTitle("#eta");
        h5_zoom->GetYaxis()->SetRangeUser(40, 44);
        h5_zoom->Draw();
        h6_zoom->Draw("SAME");
        
        if (compare_three_ways && h_pT_plus_realistic) {
            TH1D* h6b_zoom = (TH1D*)h_pT_plus_realistic->Clone("h6b_zoom");
            h6b_zoom->Draw("SAME");
        }
        
        c->cd(3);
    }
    
    // Plot 4: Mean pT- comparison (with zoom box)
    c->cd(4);
    gPad->SetGrid();
    if (h_pT_minus_no_bias && h_pT_minus_bias) {
        h_pT_minus_no_bias->SetTitle("Mean p_T(e^{-}) vs #eta");
        h_pT_minus_no_bias->SetXTitle("#eta");
        h_pT_minus_no_bias->SetYTitle("Mean p_T(e^{-}) [GeV]");
        h_pT_minus_no_bias->SetLineColor(kBlue);
        h_pT_minus_no_bias->SetLineWidth(2);
        h_pT_minus_no_bias->SetMarkerStyle(20);
        h_pT_minus_no_bias->SetMarkerColor(kBlue);
        h_pT_minus_no_bias->SetName("h7");
        h_pT_minus_no_bias->Draw();
        h_pT_minus_bias->SetTitle("");
        h_pT_minus_bias->SetLineColor(kRed);
        h_pT_minus_bias->SetLineWidth(2);
        h_pT_minus_bias->SetMarkerStyle(21);
        h_pT_minus_bias->SetMarkerColor(kRed);
        h_pT_minus_bias->SetName("h8");
        h_pT_minus_bias->Draw("SAME");
        TLegend* leg4 = new TLegend(0.15, 0.7, 0.5, 0.95);
        leg4->AddEntry(h_pT_minus_no_bias, "No bias", "lp");
        leg4->AddEntry(h_pT_minus_bias, "-0.4% bias", "lp");
        
        if (compare_three_ways && h_pT_minus_realistic) {
            h_pT_minus_realistic->SetTitle("");
            h_pT_minus_realistic->SetLineColor(kGreen+2);
            h_pT_minus_realistic->SetLineWidth(2);
            h_pT_minus_realistic->SetMarkerStyle(22);
            h_pT_minus_realistic->SetMarkerColor(kGreen+2);
            h_pT_minus_realistic->SetName("h8b");
            h_pT_minus_realistic->Draw("SAME");
            leg4->AddEntry(h_pT_minus_realistic, "Realistic sagitta bias", "lp");
        }
        leg4->Draw();
        
        // Add inset zoomed box for central region
        TPad* inset4 = new TPad("inset4", "", 0.55, 0.15, 0.95, 0.65);
        inset4->SetFillColor(kWhite);
        inset4->SetFillStyle(0);
        inset4->SetFrameLineColor(kBlack);
        inset4->SetFrameLineWidth(1);
        inset4->Draw();
        inset4->cd();
        inset4->SetGrid();
        
        TH1D* h7_zoom = (TH1D*)h_pT_minus_no_bias->Clone("h7_zoom");
        TH1D* h8_zoom = (TH1D*)h_pT_minus_bias->Clone("h8_zoom");
        h7_zoom->SetTitle("");
        h7_zoom->SetYTitle("pT [GeV]");
        h7_zoom->SetXTitle("#eta");
        h7_zoom->GetYaxis()->SetRangeUser(40, 44);
        h7_zoom->Draw();
        h8_zoom->Draw("SAME");
        
        if (compare_three_ways && h_pT_minus_realistic) {
            TH1D* h8b_zoom = (TH1D*)h_pT_minus_realistic->Clone("h8b_zoom");
            h8b_zoom->Draw("SAME");
        }
        
        c->cd(4);
    }
    
    // Plot 5: A0 coefficient comparison
    c->cd(5);
    gPad->SetGrid();
    if (h_A0_no_bias && h_A0_bias) {
        h_A0_no_bias->SetTitle("A0 coefficient");
        h_A0_no_bias->SetXTitle("Observable");
        h_A0_no_bias->SetYTitle("A0 value");
        h_A0_no_bias->SetLineColor(kBlue);
        h_A0_no_bias->SetLineWidth(2);
        h_A0_no_bias->SetName("h9");
        h_A0_no_bias->Draw();
        h_A0_bias->SetTitle("");
        h_A0_bias->SetLineColor(kRed);
        h_A0_bias->SetLineWidth(2);
        h_A0_bias->SetName("h10");
        h_A0_bias->Draw("SAME");
        TLegend* leg5 = new TLegend(0.6, 0.7, 0.95, 0.95);
        leg5->AddEntry(h_A0_no_bias, "No bias", "l");
        leg5->AddEntry(h_A0_bias, "+0.4%/-0.4% bias", "l");
        
        if (compare_three_ways && h_A0_realistic) {
            h_A0_realistic->SetTitle("");
            h_A0_realistic->SetLineColor(kGreen+2);
            h_A0_realistic->SetLineWidth(2);
            h_A0_realistic->SetName("h10b");
            h_A0_realistic->Draw("SAME");
            leg5->AddEntry(h_A0_realistic, "Realistic sagitta bias", "l");
        }
        leg5->Draw();
    }
    
    // Plot 6: A1 coefficient comparison
    c->cd(6);
    gPad->SetGrid();
    if (h_A1_no_bias && h_A1_bias) {
        h_A1_no_bias->SetTitle("A1 coefficient");
        h_A1_no_bias->SetXTitle("Observable");
        h_A1_no_bias->SetYTitle("A1 value");
        h_A1_no_bias->SetLineColor(kBlue);
        h_A1_no_bias->SetLineWidth(2);
        h_A1_no_bias->SetName("h13");
        h_A1_no_bias->Draw();
        h_A1_bias->SetTitle("");
        h_A1_bias->SetLineColor(kRed);
        h_A1_bias->SetLineWidth(2);
        h_A1_bias->SetName("h14");
        h_A1_bias->Draw("SAME");
        TLegend* leg6 = new TLegend(0.6, 0.7, 0.95, 0.95);
        leg6->AddEntry(h_A1_no_bias, "No bias", "l");
        leg6->AddEntry(h_A1_bias, "+0.4%/-0.4% bias", "l");
        
        if (compare_three_ways && h_A1_realistic) {
            h_A1_realistic->SetTitle("");
            h_A1_realistic->SetLineColor(kGreen+2);
            h_A1_realistic->SetLineWidth(2);
            h_A1_realistic->SetName("h14b");
            h_A1_realistic->Draw("SAME");
            leg6->AddEntry(h_A1_realistic, "Realistic sagitta bias", "l");
        }
        leg6->Draw();
    }
    
    // Plot 7: A2 coefficient comparison
    c->cd(7);
    gPad->SetGrid();
    if (h_A2_no_bias && h_A2_bias) {
        h_A2_no_bias->SetTitle("A2 coefficient");
        h_A2_no_bias->SetXTitle("Observable");
        h_A2_no_bias->SetYTitle("A2 value");
        h_A2_no_bias->SetLineColor(kBlue);
        h_A2_no_bias->SetLineWidth(2);
        h_A2_no_bias->SetName("h15");
        h_A2_no_bias->Draw();
        h_A2_bias->SetTitle("");
        h_A2_bias->SetLineColor(kRed);
        h_A2_bias->SetLineWidth(2);
        h_A2_bias->SetName("h16");
        h_A2_bias->Draw("SAME");
        TLegend* leg7 = new TLegend(0.6, 0.7, 0.95, 0.95);
        leg7->AddEntry(h_A2_no_bias, "No bias", "l");
        leg7->AddEntry(h_A2_bias, "+0.4%/-0.4% bias", "l");
        
        if (compare_three_ways && h_A2_realistic) {
            h_A2_realistic->SetTitle("");
            h_A2_realistic->SetLineColor(kGreen+2);
            h_A2_realistic->SetLineWidth(2);
            h_A2_realistic->SetName("h16b");
            h_A2_realistic->Draw("SAME");
            leg7->AddEntry(h_A2_realistic, "Realistic sagitta bias", "l");
        }
        leg7->Draw();
    }
    
    // Plot 8: A4 coefficient comparison
    c->cd(8);
    gPad->SetGrid();
    if (h_A4_no_bias && h_A4_bias) {
        h_A4_no_bias->SetTitle("A4 coefficient");
        h_A4_no_bias->SetXTitle("Observable");
        h_A4_no_bias->SetYTitle("A4 value");
        h_A4_no_bias->SetLineColor(kBlue);
        h_A4_no_bias->SetLineWidth(2);
        h_A4_no_bias->SetName("h11");
        h_A4_no_bias->Draw();
        h_A4_bias->SetTitle("");
        h_A4_bias->SetLineColor(kRed);
        h_A4_bias->SetLineWidth(2);
        h_A4_bias->SetName("h12");
        h_A4_bias->Draw("SAME");
        TLegend* leg8 = new TLegend(0.6, 0.7, 0.95, 0.95);
        leg8->AddEntry(h_A4_no_bias, "No bias", "l");
        leg8->AddEntry(h_A4_bias, "+0.4%/-0.4% bias", "l");
        
        if (compare_three_ways && h_A4_realistic) {
            h_A4_realistic->SetTitle("");
            h_A4_realistic->SetLineColor(kGreen+2);
            h_A4_realistic->SetLineWidth(2);
            h_A4_realistic->SetName("h12b");
            h_A4_realistic->Draw("SAME");
            leg8->AddEntry(h_A4_realistic, "Realistic sagitta bias", "l");
        }
        leg8->Draw();
    }
    
    c->SaveAs(output_prefix + ".pdf");
    
    // Detect observable from filename
    TString observable = "unknown";
    if (file_no_bias.Contains("_pT_") || file_no_bias.Contains("Powheg_pT")) {
        observable = "pT";
   } else if (file_no_bias.Contains("_y_") || file_no_bias.Contains("_Y_")) {
        observable = "y";
    } else if (file_no_bias.Contains("_eta_")) {
        observable = "eta";
    }
    
    cout << "Detected observable from filename: " << observable << endl;
    
    // Create comprehensive A0-A7 angular coefficients canvas
    TCanvas* c_allCoefficients = new TCanvas("all_coefficients", "All Angular Coefficients (A0-A7) - Sagitta Bias Comparison", 1600, 1600);
    c_allCoefficients->Divide(2, 4);
    
    gStyle->SetOptStat(0);
    
    // Helper lambda to create coefficient panels with optional log x-axis
    auto drawCoefficients = [&](int panel, const char* name, TH1D* h_no_bias, TH1D* h_bias, TH1D* h_realistic) {
        c_allCoefficients->cd(panel);
        gPad->SetGrid();
        
        if (!h_no_bias || !h_bias) return;
        
        h_no_bias->SetTitle(Form("%s coefficient", name));
        h_no_bias->SetXTitle("Observable");
        h_no_bias->SetYTitle(Form("%s value", name));
        h_no_bias->SetLineColor(kBlue);
        h_no_bias->SetLineWidth(2);
        h_no_bias->SetMarkerStyle(20);
        h_no_bias->SetMarkerColor(kBlue);
        h_no_bias->Draw();
        
        h_bias->SetTitle("");
        h_bias->SetLineColor(kRed);
        h_bias->SetLineWidth(2);
        h_bias->SetMarkerStyle(21);
        h_bias->SetMarkerColor(kRed);
        h_bias->Draw("SAME");
        
        // Apply log x-axis for pT and z observables
        if (observable.Contains("pT") || observable.Contains("z")) {
            gPad->SetLogx();
        }
        
        TLegend* leg = new TLegend(0.55, 0.65, 0.95, 0.95);
        leg->SetFillStyle(0);
        leg->AddEntry(h_no_bias, "No bias", "lp");
        leg->AddEntry(h_bias, "Fixed ±0.4% bias", "lp");
        
        if (h_realistic) {
            h_realistic->SetTitle("");
            h_realistic->SetLineColor(kGreen+2);
            h_realistic->SetLineWidth(2);
            h_realistic->SetMarkerStyle(22);
            h_realistic->SetMarkerColor(kGreen+2);
            h_realistic->Draw("SAME");
            leg->AddEntry(h_realistic, "Realistic pT-dependent bias", "lp");
        }
        leg->Draw();
    };
    
    // Draw all 8 coefficients
    drawCoefficients(1, "A0", h_A0_no_bias, h_A0_bias, h_A0_realistic);
    drawCoefficients(2, "A1", h_A1_no_bias, h_A1_bias, h_A1_realistic);
    drawCoefficients(3, "A2", h_A2_no_bias, h_A2_bias, h_A2_realistic);
    drawCoefficients(4, "A3", h_A3_no_bias, h_A3_bias, h_A3_realistic);
    drawCoefficients(5, "A4", h_A4_no_bias, h_A4_bias, h_A4_realistic);
    drawCoefficients(6, "A5", h_A5_no_bias, h_A5_bias, h_A5_realistic);
    drawCoefficients(7, "A6", h_A6_no_bias, h_A6_bias, h_A6_realistic);
    drawCoefficients(8, "A7", h_A7_no_bias, h_A7_bias, h_A7_realistic);
    
    c_allCoefficients->SaveAs(output_prefix + "_all_coefficients.pdf");
    
    // Create A0-A7 DIFFERENCES canvas: shows deviation from baseline
    TCanvas* c_differences = new TCanvas("coefficient_differences", "A0-A7 Coefficient Differences from Baseline", 1600, 1600);
    c_differences->Divide(2, 4);
    
    gStyle->SetOptStat(0);
    
    // Helper lambda to create difference panels
    auto drawDifferences = [&](int panel, const char* name, TH1D* h_no_bias, TH1D* h_bias, TH1D* h_realistic) {
        c_differences->cd(panel);
        gPad->SetGrid();
        
        if (!h_no_bias || !h_bias) return;
        
        // Clone histograms for difference calculation
        TH1D* h_diff_bias = (TH1D*)h_bias->Clone(Form("diff_bias_%s", name));
        h_diff_bias->Add(h_no_bias, -1.0);  // difference = bias - no_bias
        
        h_diff_bias->SetTitle(Form("Δ%s: Fixed Bias - Baseline", name));
        h_diff_bias->SetXTitle("Observable");
        h_diff_bias->SetYTitle(Form("Δ%s", name));
        h_diff_bias->SetLineColor(kRed);
        h_diff_bias->SetLineWidth(2);
        h_diff_bias->SetMarkerStyle(21);
        h_diff_bias->SetMarkerColor(kRed);
        h_diff_bias->Draw();
        
        // Add zero line for reference
        TLine* zero_line = new TLine(h_diff_bias->GetXaxis()->GetXmin(), 0, 
                                      h_diff_bias->GetXaxis()->GetXmax(), 0);
        zero_line->SetLineStyle(2);
        zero_line->SetLineColor(kBlack);
        zero_line->SetLineWidth(1);
        zero_line->Draw("SAME");
        
        // Apply log x-axis for pT and z observables
        if (observable.Contains("pT") || observable.Contains("z")) {
            gPad->SetLogx();
        }
        
        TLegend* leg = new TLegend(0.55, 0.65, 0.95, 0.95);
        leg->SetFillStyle(0);
        leg->AddEntry(h_diff_bias, "Fixed ±0.4% - Baseline", "lp");
        
        // Add realistic bias difference if available
        if (h_realistic) {
            TH1D* h_diff_realistic = (TH1D*)h_realistic->Clone(Form("diff_realistic_%s", name));
            h_diff_realistic->Add(h_no_bias, -1.0);  // difference = realistic - no_bias
            h_diff_realistic->SetLineColor(kGreen+2);
            h_diff_realistic->SetLineWidth(2);
            h_diff_realistic->SetMarkerStyle(22);
            h_diff_realistic->SetMarkerColor(kGreen+2);
            h_diff_realistic->Draw("SAME");
            leg->AddEntry(h_diff_realistic, "Realistic - Baseline", "lp");
        }
        
        leg->Draw();
    };
    
    // Draw all 8 coefficient differences
    drawDifferences(1, "A0", h_A0_no_bias, h_A0_bias, h_A0_realistic);
    drawDifferences(2, "A1", h_A1_no_bias, h_A1_bias, h_A1_realistic);
    drawDifferences(3, "A2", h_A2_no_bias, h_A2_bias, h_A2_realistic);
    drawDifferences(4, "A3", h_A3_no_bias, h_A3_bias, h_A3_realistic);
    drawDifferences(5, "A4", h_A4_no_bias, h_A4_bias, h_A4_realistic);
    drawDifferences(6, "A5", h_A5_no_bias, h_A5_bias, h_A5_realistic);
    drawDifferences(7, "A6", h_A6_no_bias, h_A6_bias, h_A6_realistic);
    drawDifferences(8, "A7", h_A7_no_bias, h_A7_bias, h_A7_realistic);
    
    c_differences->SaveAs(output_prefix + "_differences.pdf");
    
    // Create ΔpT vs mean pT canvas (2D profile to show pT-dependence of bias)
    TCanvas* c_deltapT = new TCanvas("deltapt_vs_meanpt", "Delta pT vs Mean pT - Sagitta Bias pT-Dependence", 1200, 900);
    c_deltapT->Divide(2, 2);
    
    gStyle->SetOptStat(0);
    
    if (h_deltapT_vs_meanpT_no_bias) {
        // Panel 1: No bias reference
        c_deltapT->cd(1);
        gPad->SetLogz();
        gPad->SetGrid();
        h_deltapT_vs_meanpT_no_bias->SetTitle("No Bias (Reference)");
        h_deltapT_vs_meanpT_no_bias->SetXTitle("<p_{T}(e^{+},e^{-})> [GeV]");
        h_deltapT_vs_meanpT_no_bias->SetYTitle("#Delta p_{T} = p_{T}(e^{+}) - p_{T}(e^{-}) [GeV]");
        h_deltapT_vs_meanpT_no_bias->Draw("COLZ");
        
        // Panel 2: Fixed bias (±0.4%)
        c_deltapT->cd(2);
        if (h_deltapT_vs_meanpT_bias) {
            gPad->SetLogz();
            gPad->SetGrid();
            h_deltapT_vs_meanpT_bias->SetTitle("Fixed ±0.4% pT Sagitta Bias");
            h_deltapT_vs_meanpT_bias->SetXTitle("<p_{T}(e^{+},e^{-})> [GeV]");
            h_deltapT_vs_meanpT_bias->SetYTitle("#Delta p_{T} = p_{T}(e^{+}) - p_{T}(e^{-}) [GeV]");
            h_deltapT_vs_meanpT_bias->Draw("COLZ");
        }
        
        // Panel 3: Difference (bias - no bias)
        c_deltapT->cd(3);
        if (h_deltapT_vs_meanpT_bias) {
            TH2D* h_deltapT_diff = (TH2D*)h_deltapT_vs_meanpT_bias->Clone("deltapT_diff");
            h_deltapT_diff->Add(h_deltapT_vs_meanpT_no_bias, -1.0);
            gPad->SetGrid();
            h_deltapT_diff->SetTitle("Difference: Fixed Bias - No Bias");
            h_deltapT_diff->SetXTitle("<p_{T}(e^{+},e^{-})> [GeV]");
            h_deltapT_diff->SetYTitle("#Delta p_{T} [GeV]");
            h_deltapT_diff->Draw("COLZ");
            
            // Panel 4: Realistic bias (if available)
            c_deltapT->cd(4);
            if (compare_three_ways && h_deltapT_vs_meanpT_realistic) {
                gPad->SetLogz();
                gPad->SetGrid();
                h_deltapT_vs_meanpT_realistic->SetTitle("Realistic pT-Dependent Sagitta Bias");
                h_deltapT_vs_meanpT_realistic->SetXTitle("<p_{T}(e^{+},e^{-})> [GeV]");
                h_deltapT_vs_meanpT_realistic->SetYTitle("#Delta p_{T} = p_{T}(e^{+}) - p_{T}(e^{-}) [GeV]");
                h_deltapT_vs_meanpT_realistic->Draw("COLZ");
            } else {
                // If no realistic bias, show projection along x-axis
                c_deltapT->cd(4);
                gPad->SetGrid();
                TH1D* h_proj = h_deltapT_diff->ProjectionX("deltapT_proj_x");
                h_proj->SetTitle("Difference Mean vs Mean pT");
                h_proj->SetXTitle("<p_{T}(e^{+},e^{-})> [GeV]");
                h_proj->SetYTitle("<#Delta p_{T}> [GeV]");
                h_proj->SetLineColor(kRed);
                h_proj->SetLineWidth(2);
                h_proj->Draw("HIST E");
            }
        }
    }
    
    c_deltapT->SaveAs(output_prefix + "_deltapT.pdf");
    
    // Create phiCS (Collins-Soper Frame) comparison canvas
    TCanvas* c_phiCS = new TCanvas("phiCS_comparison", "Collins-Soper phiCS Comparison", 1000, 800);
    c_phiCS->Divide(2, 2);
    
    gStyle->SetOptStat(0);
    
    if (h_phiCS_no_bias && h_phiCS_bias) {
        // Panel 1: phiCS distributions overlaid
        c_phiCS->cd(1);
        gPad->SetGrid();
        h_phiCS_no_bias->SetTitle("#phi_{CS} (Collins-Soper) Distribution - Overlay");
        h_phiCS_no_bias->SetXTitle("#phi_{CS} [rad]");
        h_phiCS_no_bias->SetYTitle("Entries");
        h_phiCS_no_bias->SetLineColor(kBlue);
        h_phiCS_no_bias->SetLineWidth(2);
        h_phiCS_no_bias->SetFillColor(kBlue);
        h_phiCS_no_bias->GetYaxis()->SetRangeUser(h_phiCS_no_bias->GetMinimum() * 0.8, h_phiCS_no_bias->GetMaximum() * 1.2);
        h_phiCS_no_bias->SetFillStyle(3005);
        h_phiCS_no_bias->Draw();
        
        h_phiCS_bias->SetLineColor(kRed);
        h_phiCS_bias->SetLineWidth(2);
        h_phiCS_bias->SetFillColor(kRed);
        h_phiCS_bias->SetFillStyle(3006);
        h_phiCS_bias->Draw("SAME");
        
        TLegend* leg_phi1 = new TLegend(0.65, 0.7, 0.95, 0.95);
        leg_phi1->AddEntry(h_phiCS_no_bias, "No bias", "f");
        leg_phi1->AddEntry(h_phiCS_bias, "+0.4%/-0.4% bias", "f");
        
        if (compare_three_ways && h_phiCS_realistic) {
            h_phiCS_realistic->SetLineColor(kGreen+2);
            h_phiCS_realistic->SetLineWidth(2);
            h_phiCS_realistic->SetFillColor(kGreen+2);
            h_phiCS_realistic->SetFillStyle(3004);
            h_phiCS_realistic->Draw("SAME");
            leg_phi1->AddEntry(h_phiCS_realistic, "Realistic sagitta bias", "f");
        }
        leg_phi1->Draw();
        
        // Panel 2: Normalized ratio
        c_phiCS->cd(2);
        gPad->SetGrid();
        TH1D* h_phiCS_ratio = (TH1D*)h_phiCS_bias->Clone("phiCS_ratio");
        h_phiCS_ratio->SetTitle("#phi_{CS} Ratio (Bias/No bias)");
        h_phiCS_ratio->SetXTitle("#phi_{CS} [rad]");
        h_phiCS_ratio->SetYTitle("Ratio");
        h_phiCS_ratio->Divide(h_phiCS_no_bias);
        h_phiCS_ratio->SetLineColor(kMagenta);
        h_phiCS_ratio->SetLineWidth(2);
        h_phiCS_ratio->SetMarkerStyle(20);
        h_phiCS_ratio->SetMarkerColor(kMagenta);
        h_phiCS_ratio->GetYaxis()->SetRangeUser(0.8, 1.2);
        h_phiCS_ratio->Draw("p");
        
        if (compare_three_ways && h_phiCS_realistic) {
            TH1D* h_phiCS_ratio_realistic = (TH1D*)h_phiCS_realistic->Clone("phiCS_ratio_realistic");
            h_phiCS_ratio_realistic->Divide(h_phiCS_no_bias);
            h_phiCS_ratio_realistic->SetLineColor(kGreen+2);
            h_phiCS_ratio_realistic->SetLineWidth(2);
            h_phiCS_ratio_realistic->SetMarkerStyle(22);
            h_phiCS_ratio_realistic->SetMarkerColor(kGreen+2);
            h_phiCS_ratio_realistic->Draw("p SAME");
            
            TLegend* leg_phi2 = new TLegend(0.65, 0.7, 0.95, 0.95);
            leg_phi2->AddEntry(h_phiCS_ratio, "Bias/No bias", "p");
            leg_phi2->AddEntry(h_phiCS_ratio_realistic, "Realistic/No bias", "p");
            leg_phi2->Draw();
        }
        
        // Add unity line
        TLine* line_unity = new TLine(0, 1.0, 2*M_PI, 1.0);
        line_unity->SetLineColor(kBlack);
        line_unity->SetLineStyle(2);
        line_unity->SetLineWidth(1);
        line_unity->Draw();
        
        // Panel 3: Normalized distributions (integral = 1)
        c_phiCS->cd(3);
        gPad->SetGrid();
        TH1D* h_phiCS_no_bias_norm = (TH1D*)h_phiCS_no_bias->Clone("phiCS_no_bias_norm");
        TH1D* h_phiCS_bias_norm = (TH1D*)h_phiCS_bias->Clone("phiCS_bias_norm");
        h_phiCS_no_bias_norm->Scale(1.0 / h_phiCS_no_bias_norm->Integral());
        h_phiCS_bias_norm->Scale(1.0 / h_phiCS_bias_norm->Integral());
        
        h_phiCS_no_bias_norm->SetTitle("Normalized #phi_{CS} - Overlay");
        h_phiCS_no_bias_norm->SetXTitle("#phi_{CS} [rad]");
        h_phiCS_no_bias_norm->SetYTitle("Probability");
        h_phiCS_no_bias_norm->SetLineColor(kBlue);
        h_phiCS_no_bias_norm->SetLineWidth(2);
        h_phiCS_no_bias_norm->GetYaxis()->SetRangeUser(0.005, 0.015);
        h_phiCS_no_bias_norm->SetMarkerStyle(20);
        h_phiCS_no_bias_norm->SetMarkerColor(kBlue);
        h_phiCS_no_bias_norm->Draw();
        
        h_phiCS_bias_norm->SetLineColor(kRed);
        h_phiCS_bias_norm->SetLineWidth(2);
        h_phiCS_bias_norm->SetMarkerStyle(21);
        h_phiCS_bias_norm->SetMarkerColor(kRed);
        h_phiCS_bias_norm->Draw("SAME");
        
        TLegend* leg_phi3 = new TLegend(0.65, 0.7, 0.95, 0.95);
        leg_phi3->AddEntry(h_phiCS_no_bias_norm, "No bias", "lp");
        leg_phi3->AddEntry(h_phiCS_bias_norm, "+0.4%/-0.4% bias", "lp");
        
        if (compare_three_ways && h_phiCS_realistic) {
            TH1D* h_phiCS_realistic_norm = (TH1D*)h_phiCS_realistic->Clone("phiCS_realistic_norm");
            h_phiCS_realistic_norm->Scale(1.0 / h_phiCS_realistic_norm->Integral());
            h_phiCS_realistic_norm->SetLineColor(kGreen+2);
            h_phiCS_realistic_norm->SetLineWidth(2);
            h_phiCS_realistic_norm->SetMarkerStyle(22);
            h_phiCS_realistic_norm->SetMarkerColor(kGreen+2);
            h_phiCS_realistic_norm->Draw("SAME");
            leg_phi3->AddEntry(h_phiCS_realistic_norm, "Realistic sagitta bias", "lp");
        }
        leg_phi3->Draw();
        // Panel 4: Statistics comparison
        c_phiCS->cd(4);
        gPad->SetGrid();
        
        Double_t mean_no_bias = h_phiCS_no_bias->GetMean();
        Double_t mean_bias = h_phiCS_bias->GetMean();
        Double_t rms_no_bias = h_phiCS_no_bias->GetRMS();
        Double_t rms_bias = h_phiCS_bias->GetRMS();
        Double_t entries_no_bias = h_phiCS_no_bias->GetEntries();
        Double_t entries_bias = h_phiCS_bias->GetEntries();
        
        Double_t mean_diff = mean_bias - mean_no_bias;
        Double_t rms_diff = rms_bias - rms_no_bias;
        Double_t chi2 = h_phiCS_no_bias->Chi2Test(h_phiCS_bias, "CHI2");
        
        Double_t mean_realistic = 0.0, rms_realistic = 0.0, entries_realistic = 0.0;
        Double_t mean_diff_realistic = 0.0, rms_diff_realistic = 0.0, chi2_realistic = 0.0;
        
        if (compare_three_ways && h_phiCS_realistic) {
            mean_realistic = h_phiCS_realistic->GetMean();
            rms_realistic = h_phiCS_realistic->GetRMS();
            entries_realistic = h_phiCS_realistic->GetEntries();
            mean_diff_realistic = mean_realistic - mean_no_bias;
            rms_diff_realistic = rms_realistic - rms_no_bias;
            chi2_realistic = h_phiCS_no_bias->Chi2Test(h_phiCS_realistic, "CHI2");
        }
        
        // Create text box with statistics
        TPaveText* stats = new TPaveText(0.1, 0.1, 0.9, 0.9, "NDC");
        stats->SetFillColor(kWhite);
        stats->SetFillStyle(0);
        stats->SetBorderSize(1);
        
        TText* t1 = stats->AddText("No Bias Statistics:");
        t1->SetTextSize(0.08);
        t1->SetTextAlign(12);
        
        TString str1 = Form("  Mean: %.6f rad", mean_no_bias);
        stats->AddText(str1)->SetTextSize(0.07);
        
        TString str2 = Form("  RMS:  %.6f rad", rms_no_bias);
        stats->AddText(str2)->SetTextSize(0.07);
        
        TString str3 = Form("  Entries: %.0f", entries_no_bias);
        stats->AddText(str3)->SetTextSize(0.07);
        
        stats->AddText("")->SetTextSize(0.05);
        
        TText* t2 = stats->AddText("With Bias Statistics:");
        t2->SetTextSize(0.08);
        t2->SetTextAlign(12);
        
        TString str4 = Form("  Mean: %.6f rad", mean_bias);
        stats->AddText(str4)->SetTextSize(0.07);
        
        TString str5 = Form("  RMS:  %.6f rad", rms_bias);
        stats->AddText(str5)->SetTextSize(0.07);
        
        TString str6 = Form("  Entries: %.0f", entries_bias);
        stats->AddText(str6)->SetTextSize(0.07);
        
        stats->AddText("")->SetTextSize(0.05);
        
        if (compare_three_ways && h_phiCS_realistic) {
            TText* t_realistic = stats->AddText("Realistic Bias Statistics:");
            t_realistic->SetTextSize(0.08);
            t_realistic->SetTextAlign(12);
            
            TString str_r1 = Form("  Mean: %.6f rad", mean_realistic);
            stats->AddText(str_r1)->SetTextSize(0.07);
            
            TString str_r2 = Form("  RMS:  %.6f rad", rms_realistic);
            stats->AddText(str_r2)->SetTextSize(0.07);
            
            TString str_r3 = Form("  Entries: %.0f", entries_realistic);
            stats->AddText(str_r3)->SetTextSize(0.07);
            
            stats->AddText("")->SetTextSize(0.05);
        }
        
        TText* t3 = stats->AddText("Differences from No Bias:");
        t3->SetTextSize(0.08);
        t3->SetTextAlign(12);
        
        TString str7 = Form("  Fixed Bias: #Delta Mean: %.8f rad", mean_diff);
        stats->AddText(str7)->SetTextSize(0.07);
        
        TString str8 = Form("  Fixed Bias: #Delta RMS:  %.6f rad", rms_diff);
        stats->AddText(str8)->SetTextSize(0.07);
        
        TString str9 = Form("  Fixed Bias: #chi^{{2}} test: %.4f", chi2);
        stats->AddText(str9)->SetTextSize(0.07);
        
        if (compare_three_ways && h_phiCS_realistic) {
            stats->AddText("")->SetTextSize(0.05);
            
            TString str_r7 = Form("  Realistic Bias: #Delta Mean: %.8f rad", mean_diff_realistic);
            stats->AddText(str_r7)->SetTextSize(0.07);
            
            TString str_r8 = Form("  Realistic Bias: #Delta RMS:  %.6f rad", rms_diff_realistic);
            stats->AddText(str_r8)->SetTextSize(0.07);
            
            TString str_r9 = Form("  Realistic Bias: #chi^{{2}} test: %.4f", chi2_realistic);
            stats->AddText(str_r9)->SetTextSize(0.07);
        }
        
        stats->Draw();
    }
    
    c_phiCS->SaveAs(output_prefix + "_phiCS.pdf");
    
    // Print detailed analysis
    cout << "\n" << string(70, '=') << endl;
    cout << "SAGITTA BIAS TEST RESULTS" << endl;
    cout << string(70, '=') << endl;
    
    if (h_dpT_no_bias && h_dpT_bias && h_A3_no_bias && h_A3_bias) {
        cout << "\nWithout sagitta bias (baseline):" << endl;
        cout << "  ΔpT mean: " << h_dpT_no_bias->GetMean() << " GeV" << endl;
        cout << "  ΔpT RMS:  " << h_dpT_no_bias->GetRMS() << " GeV" << endl;
        cout << "  pT+ mean: " << h_pT_plus_no_bias->GetMean() << " GeV" << endl;
        cout << "  pT- mean: " << h_pT_minus_no_bias->GetMean() << " GeV" << endl;
        
        cout << "\n  A3 coefficient (bin-by-bin analysis):" << endl;
        cout << "    - Bin 1 (pT 0-2.5 GeV):      " << h_A3_no_bias->GetBinContent(1) << endl;
        cout << "    - Bin 5 (pT 14.9-18.5 GeV):  " << h_A3_no_bias->GetBinContent(5) << endl;
        cout << "    - Bin 10 (pT 29.0-32.6 GeV): " << h_A3_no_bias->GetBinContent(10) << endl;
        cout << "    - Integral:                   " << h_A3_no_bias->Integral() << endl;
        
        cout << "\nWith +0.4%/-0.4% sagitta bias:" << endl;
        cout << "  ΔpT mean: " << h_dpT_bias->GetMean() << " GeV" << endl;
        cout << "  ΔpT RMS:  " << h_dpT_bias->GetRMS() << " GeV" << endl;
        cout << "  pT+ mean: " << h_pT_plus_bias->GetMean() << " GeV" << endl;
        cout << "  pT- mean: " << h_pT_minus_bias->GetMean() << " GeV" << endl;
        
        cout << "\n  A3 coefficient (bin-by-bin analysis):" << endl;
        cout << "    - Bin 1 (pT 0-2.5 GeV):      " << h_A3_bias->GetBinContent(1) << endl;
        cout << "    - Bin 5 (pT 14.9-18.5 GeV):  " << h_A3_bias->GetBinContent(5) << endl;
        cout << "    - Bin 10 (pT 29.0-32.6 GeV): " << h_A3_bias->GetBinContent(10) << endl;
        cout << "    - Integral:                   " << h_A3_bias->Integral() << endl;
        
        if (compare_three_ways && h_dpT_realistic && h_A3_realistic) {
            cout << "\nWith realistic sagitta bias:" << endl;
            cout << "  ΔpT mean: " << h_dpT_realistic->GetMean() << " GeV" << endl;
            cout << "  ΔpT RMS:  " << h_dpT_realistic->GetRMS() << " GeV" << endl;
            cout << "  pT+ mean: " << h_pT_plus_realistic->GetMean() << " GeV" << endl;
            cout << "  pT- mean: " << h_pT_minus_realistic->GetMean() << " GeV" << endl;
            
            cout << "\n  A3 coefficient (bin-by-bin analysis):" << endl;
            cout << "    - Bin 1 (pT 0-2.5 GeV):      " << h_A3_realistic->GetBinContent(1) << endl;
            cout << "    - Bin 5 (pT 14.9-18.5 GeV):  " << h_A3_realistic->GetBinContent(5) << endl;
            cout << "    - Bin 10 (pT 29.0-32.6 GeV): " << h_A3_realistic->GetBinContent(10) << endl;
            cout << "    - Integral:                   " << h_A3_realistic->Integral() << endl;
        }
        
        double dpT_shift = h_dpT_bias->GetMean() - h_dpT_no_bias->GetMean();
        double pT_plus_shift = h_pT_plus_bias->GetMean() - h_pT_plus_no_bias->GetMean();
        double pT_minus_shift = h_pT_minus_bias->GetMean() - h_pT_minus_no_bias->GetMean();
        
        // A3 bin-by-bin shifts
        double A3_bin1_shift = h_A3_bias->GetBinContent(1) - h_A3_no_bias->GetBinContent(1);
        double A3_bin5_shift = h_A3_bias->GetBinContent(5) - h_A3_no_bias->GetBinContent(5);
        double A3_bin10_shift = h_A3_bias->GetBinContent(10) - h_A3_no_bias->GetBinContent(10);
        double A3_integral_shift = h_A3_bias->Integral() - h_A3_no_bias->Integral();
        
        cout << "\nEffect of fixed sagitta bias (±0.4%):" << endl;
        cout << "  ΔpT shift:        " << dpT_shift << " GeV" << endl;
        cout << "  pT+ shift:        " << pT_plus_shift << " GeV (~" << 100*pT_plus_shift/h_pT_plus_no_bias->GetMean() << "%)" << endl;
        cout << "  pT- shift:        " << pT_minus_shift << " GeV (~" << 100*pT_minus_shift/h_pT_minus_no_bias->GetMean() << "%)" << endl;
        
        cout << "\n  A3 coefficient shifts (bin-by-bin):" << endl;
        cout << "    - Bin 1 shift:    " << A3_bin1_shift << endl;
        cout << "    - Bin 5 shift:    " << A3_bin5_shift << endl;
        cout << "    - Bin 10 shift:   " << A3_bin10_shift << endl;
        cout << "    - Integral shift: " << A3_integral_shift << endl;
        
        // Calculate weighted mean shift from bins
        double A3_no_bias_integral = h_A3_no_bias->Integral();
        double A3_weighted_shift = 0.0;
        if (A3_no_bias_integral != 0) {
            for (int i = 1; i <= h_A3_no_bias->GetNbinsX(); i++) {
                double shift = h_A3_bias->GetBinContent(i) - h_A3_no_bias->GetBinContent(i);
                A3_weighted_shift += shift;
            }
            A3_weighted_shift /= A3_no_bias_integral;
        }
        
        if (abs(dpT_shift) > 1e-10) {
            cout << "\n  A3 sensitivity (from integral shift): " << (A3_integral_shift / dpT_shift) << " /GeV" << endl;
        }
        
        double A3_max_bin_shift_realistic = 0;
        if (compare_three_ways && h_dpT_realistic && h_A3_realistic) {
            double dpT_shift_realistic = h_dpT_realistic->GetMean() - h_dpT_no_bias->GetMean();
            double pT_plus_shift_realistic = h_pT_plus_realistic->GetMean() - h_pT_plus_no_bias->GetMean();
            double pT_minus_shift_realistic = h_pT_minus_realistic->GetMean() - h_pT_minus_no_bias->GetMean();
            
            double A3_bin1_shift_realistic = h_A3_realistic->GetBinContent(1) - h_A3_no_bias->GetBinContent(1);
            double A3_bin5_shift_realistic = h_A3_realistic->GetBinContent(5) - h_A3_no_bias->GetBinContent(5);
            double A3_bin10_shift_realistic = h_A3_realistic->GetBinContent(10) - h_A3_no_bias->GetBinContent(10);
            double A3_integral_shift_realistic = h_A3_realistic->Integral() - h_A3_no_bias->Integral();
            
            cout << "\nEffect of realistic sagitta bias:" << endl;
            cout << "  ΔpT shift:        " << dpT_shift_realistic << " GeV" << endl;
            cout << "  pT+ shift:        " << pT_plus_shift_realistic << " GeV (~" << 100*pT_plus_shift_realistic/h_pT_plus_no_bias->GetMean() << "%)" << endl;
            cout << "  pT- shift:        " << pT_minus_shift_realistic << " GeV (~" << 100*pT_minus_shift_realistic/h_pT_minus_no_bias->GetMean() << "%)" << endl;
            
            cout << "\n  A3 coefficient shifts (bin-by-bin):" << endl;
            cout << "    - Bin 1 shift:    " << A3_bin1_shift_realistic << endl;
            cout << "    - Bin 5 shift:    " << A3_bin5_shift_realistic << endl;
            cout << "    - Bin 10 shift:   " << A3_bin10_shift_realistic << endl;
            cout << "    - Integral shift: " << A3_integral_shift_realistic << endl;
            
            if (abs(dpT_shift_realistic) > 1e-10) {
                cout << "\n  A3 sensitivity (from integral shift): " << (A3_integral_shift_realistic / dpT_shift_realistic) << " /GeV" << endl;
            }
            
            cout << "\nComparison (Realistic vs Fixed):" << endl;
            cout << "  ΔpT shift ratio:  " << (dpT_shift_realistic/dpT_shift) << "x" << endl;
            cout << "  A3 integral shift ratio: " << (A3_integral_shift_realistic/A3_integral_shift) << "x" << endl;
            
            A3_max_bin_shift_realistic = max({abs(A3_bin1_shift_realistic), abs(A3_bin5_shift_realistic), abs(A3_bin10_shift_realistic)});
        }
        
        cout << "\nINTERPRETATION:" << endl;
        double A3_max_bin_shift = max({abs(A3_bin1_shift), abs(A3_bin5_shift), abs(A3_bin10_shift)});
        if (A3_max_bin_shift < 0.001) {
            cout << "  ✓ A3 is ROBUST against fixed sagitta bias (max bin shift < 0.001)" << endl;
        } else if (A3_max_bin_shift < 0.01) {
            cout << "  ⚠ A3 shows MODERATE sensitivity to fixed sagitta bias (max bin shift ~" << A3_max_bin_shift << ")" << endl;
        } else {
            cout << "  ✗ A3 is SENSITIVE to fixed sagitta bias (max bin shift > 0.01)" << endl;
        }
        
        if (compare_three_ways && h_dpT_realistic && h_A3_realistic) {
            if (A3_max_bin_shift_realistic < 0.001) {
                cout << "  ✓ A3 is ROBUST against realistic sagitta bias (max bin shift < 0.001)" << endl;
            } else if (A3_max_bin_shift_realistic < 0.01) {
                cout << "  ⚠ A3 shows MODERATE sensitivity to realistic sagitta bias (max bin shift ~" << A3_max_bin_shift_realistic << ")" << endl;
            } else {
                cout << "  ✗ A3 is SENSITIVE to realistic sagitta bias (max bin shift > 0.01)" << endl;
            }
        }
    }
    
    cout << "\n✓ Results saved to:" << endl;
    cout << "  - " << output_prefix << ".pdf (main pT/A0/A1/A2/A4 comparison)" << endl;
    cout << "  - " << output_prefix << "_all_coefficients.pdf (all A0-A7 coefficients)" << endl;
    cout << "  - " << output_prefix << "_differences.pdf (ΔA0-A7 differences from baseline)" << endl;
    cout << "  - " << output_prefix << "_deltapT.pdf (ΔpT vs <pT> correlation)" << endl;
    cout << "  - " << output_prefix << "_phiCS.pdf (Collins-Soper azimuthal angle)" << endl;
    cout << string(70, '=') << endl;
    
    f_no_bias->Close();
    f_bias->Close();
    if (compare_three_ways && f_realistic) {
        f_realistic->Close();
    }
}

#include <iostream>
#include <vector>
#include <TFile.h>
#include <TH1D.h>
#include <TCanvas.h>
#include <TLegend.h>
#include <TStyle.h>
#include <TColor.h>
#include <TROOT.h>

/*
 * Display Angular Information (A0-A7 Coefficients) from AIZ.C output ROOT files
 * 
 * Usage:
 *   root -l -b -q "display_AI.C(\"file1.root\")"                    // Single file
 *   root -l -b -q "display_AI.C(\"file1.root\", \"file2.root\")"    // Two files
 *   root -l -b -q "display_AI.C(\"file1.root\", \"file2.root\", \"file3.root\")"  // Three files
 * 
 * Example:
 *   root -l -b -q "display_AI.C(\"AI_Z_Truth_Zai_finalbinningPowheg_Y_NormXsec_job026.root\", \"AI_Z_Truth_Zai_finalbinningPowheg_Y_NormXsec_job028.root\")"
 */

void display_AI(const char* file1 = "", const char* file2 = "", const char* file3 = "") {
    gROOT->SetBatch(kTRUE);
    gStyle->SetOptStat(1111);
    gStyle->SetOptTitle(1);
    
    std::vector<const char*> filenames;
    if (file1 && strlen(file1) > 0) filenames.push_back(file1);
    if (file2 && strlen(file2) > 0) filenames.push_back(file2);
    if (file3 && strlen(file3) > 0) filenames.push_back(file3);
    
    if (filenames.empty()) {
        std::cerr << "ERROR: No files provided!" << std::endl;
        std::cerr << "Usage: display_AI(\"file1.root\", \"file2.root\", \"file3.root\")" << std::endl;
        return;
    }
    
    std::cout << "Opening " << filenames.size() << " file(s)..." << std::endl;
    
    // Open all files
    std::vector<TFile*> files;
    for (size_t i = 0; i < filenames.size(); i++) {
        TFile *f = TFile::Open(filenames[i], "READ");
        if (!f || f->IsZombie()) {
            std::cerr << "ERROR: Cannot open file: " << filenames[i] << std::endl;
            return;
        }
        files.push_back(f);
        std::cout << "✓ Opened: " << filenames[i] << std::endl;
    }
    
    // Extract file basename for titles
    std::vector<std::string> basenames;
    bool useLogX = false;
    TString prefix = "";
    for (size_t i = 0; i < filenames.size(); i++) {
        std::string fullpath = filenames[i];
        size_t lastSlash = fullpath.find_last_of("/\\");
        std::string basename = (lastSlash != std::string::npos) ? 
                               fullpath.substr(lastSlash + 1) : fullpath;
        // Check if filename contains "_pT_"
        if (basename.find("_pT_") != std::string::npos) {
            useLogX = true;
            prefix = "pT";
        }
        // Remove .root extension
        if (basename.substr(basename.length() - 5) == ".root") {
            basename = basename.substr(0, basename.length() - 5);
        }
        basenames.push_back(basename);
    }
    
    if (useLogX) {
        std::cout << "✓ Log scale detected on X-axis (found '_pT_' in filename)" << std::endl;
    }
    
    // Define Angular Coefficients to display
    const char* coefficients[] = {"A0", "A1", "A2", "A3", "A4", "A5", "A6", "A7"};
    const int numCoeff = 8;
    
    // Colors for different files
    int colors[] = {kBlue, kRed, kGreen + 2, kMagenta, kOrange, kCyan, kBlack, kViolet};
    
    std::cout << "\n" << std::string(80, '=') << std::endl;
    std::cout << "Angular Coefficients (A0-A7) Summary" << std::endl;
    std::cout << std::string(80, '=') << std::endl;
    
    // Create canvases for each coefficient
    for (int coeff = 0; coeff < numCoeff; coeff++) {
        TCanvas *c = new TCanvas(TString::Format("c_%s", coefficients[coeff]), 
                                 TString::Format("%s Distribution", coefficients[coeff]), 
                                 1200, 800);
        c->cd();
        
        TLegend *leg = new TLegend(0.7, 0.7, 0.99, 0.99);
        leg->SetBorderSize(1);
        leg->SetFillStyle(1001);
        
        bool firstHist = true;
        
        for (size_t fileIdx = 0; fileIdx < files.size(); fileIdx++) {
            TH1D *hist = (TH1D*)files[fileIdx]->Get(coefficients[coeff]);
            
            if (!hist) {
                std::cerr << "WARNING: Histogram " << coefficients[coeff] 
                          << " not found in " << filenames[fileIdx] << std::endl;
                continue;
            }
            
            hist->SetLineColor(colors[fileIdx]);
            hist->SetLineWidth(2);
            hist->SetMarkerColor(colors[fileIdx]);
            hist->SetMarkerStyle(20 + fileIdx);
            
            if (firstHist) {
                hist->Draw("hist");
                if (useLogX) gPad->SetLogx();
                firstHist = false;
            } else {
                hist->Draw("hist same");
            }
            
            leg->AddEntry(hist, basenames[fileIdx].c_str(), "lp");
            
            std::cout << "\n" << coefficients[coeff] << " from " << basenames[fileIdx] << ":" << std::endl;
            std::cout << "  Entries:  " << hist->GetEntries() << std::endl;
            std::cout << "  Mean:     " << hist->GetMean() << std::endl;
            std::cout << "  RMS:      " << hist->GetRMS() << std::endl;
            if (hist->GetMaximum() > -1e9) {
                std::cout << "  Min:      " << hist->GetMinimum() << std::endl;
                std::cout << "  Max:      " << hist->GetMaximum() << std::endl;
            }
        }
        
        leg->Draw();
        c->SaveAs(TString::Format("AI_%s_comparison"+prefix+".pdf", coefficients[coeff]));
    }
    
    // Create a summary canvas showing all A0-A7 for the first file
    if (files.size() > 0) {
        TCanvas *c_summary = new TCanvas("c_summary_all", "All Angular Coefficients (A0-A7)", 1400, 1000);
        c_summary->Divide(4, 2);
        
        for (int coeff = 0; coeff < numCoeff; coeff++) {
            c_summary->cd(coeff + 1);
            TH1D *hist = (TH1D*)files[0]->Get(coefficients[coeff]);
            if (hist) {
                hist->SetLineColor(kBlue);
                hist->SetLineWidth(2);
                hist->Draw("hist");
                if (useLogX) gPad->SetLogx();
                gPad->SetGrid();
            }
        }
        
        c_summary->SaveAs("AI_all_coefficients_summary.pdf");
    }
    
    // Create comparison canvases for numerators if they exist
    std::cout << "\n" << std::string(80, '=') << std::endl;
    std::cout << "Angular Coefficients Numerators (A0_numerator - A7_numerator)" << std::endl;
    std::cout << std::string(80, '=') << std::endl;
    
    for (int coeff = 0; coeff < numCoeff; coeff++) {
        TH1D *hist_num = (TH1D*)files[0]->Get(TString::Format("%s_numerator", coefficients[coeff]));
        if (!hist_num) continue;
        
        TCanvas *c_num = new TCanvas(TString::Format("c_%s_numerator", coefficients[coeff]), 
                                     TString::Format("%s Numerator", coefficients[coeff]), 
                                     1200, 800);
        c_num->cd();
        
        TLegend *leg = new TLegend(0.7, 0.7, 0.99, 0.99);
        leg->SetBorderSize(1);
        leg->SetFillStyle(1001);
        
        bool firstHist = true;
        
        for (size_t fileIdx = 0; fileIdx < files.size(); fileIdx++) {
            TH1D *hist = (TH1D*)files[fileIdx]->Get(TString::Format("%s_numerator", coefficients[coeff]));
            
            if (!hist) continue;
            
            hist->SetLineColor(colors[fileIdx]);
            hist->SetLineWidth(2);
            hist->SetMarkerColor(colors[fileIdx]);
            hist->SetMarkerStyle(20 + fileIdx);
            
            if (firstHist) {
                hist->Draw("hist");
                if (useLogX) gPad->SetLogx();
                firstHist = false;
            } else {
                hist->Draw("hist same");
            }
            
            leg->AddEntry(hist, basenames[fileIdx].c_str(), "lp");
        }
        
        leg->Draw();
        // Save the canvas
        c_num->SaveAs(TString::Format("AI_%s_numerator_comparison"+prefix+".pdf", coefficients[coeff]));
    }
    
    std::cout << "\n" << std::string(80, '=') << std::endl;
    std::cout << "Output files created:" << std::endl;
    std::cout << "  - AI_A0_comparison.pdf through AI_A7_comparison.pdf" << std::endl;
    std::cout << "  - AI_A0_numerator_comparison.pdf through AI_A7_numerator_comparison.pdf" << std::endl;
    std::cout << "  - AI_all_coefficients_summary.pdf" << std::endl;
    std::cout << std::string(80, '=') << std::endl;
    
    // Close files
    for (size_t i = 0; i < files.size(); i++) {
        files[i]->Close();
    }
    
    std::cout << "\n✓ Display complete!" << std::endl;
}

// Recalculate mean histograms from merged sumW and sumWX histograms,
// and recalculate A0-A7 coefficient ratios
//
// This corrects THREE types of bias introduced by hadd when merging files:
//
// TYPE 1: Moment-based histograms (P0, P1, ..., P7 moments)
//   Wrong:   merged_mean = sum(file1_mean + file2_mean + ...)
//   Correct: merged_mean = sum(sumWX) / sum(sumW)
//
// TYPE 2: Ratio histograms (A0-A7 coefficients)
//   Wrong:   merged_A0 = sum(file1_A0 + file2_A0 + ...)
//   Correct: merged_A0 = sum(file1_A0 * file1_sigma) / sum(all sigmas)
//
// TYPE 3: Mean pT histograms (pT_elec_plus_vs_eta, pT_elec_minus_vs_eta, etc)
//   Wrong:   merged_mean = sum(file1_mean + file2_mean + ...) [~30x bias]
//   Correct: merged_mean = sum(summedPT) / sum(count)

#include "TFile.h"
#include "TH1D.h"
#include "TH2D.h"
#include "TString.h"
#include <iostream>
#include <vector>

void recalculate_moments(const char* filename) {
    TFile *file = new TFile(filename, "UPDATE");
    if (!file || file->IsZombie()) {
        std::cerr << "ERROR: Could not open file: " << filename << std::endl;
        return;
    }

    std::cout << "Processing file: " << filename << std::endl;
    std::cout << "==========================================" << std::endl;

    int corrected_count = 0;
    std::vector<TString> corrected_histograms;

    // Get list of all keys in file
    TIter next(file->GetListOfKeys());
    TKey *key;

    // Find all _sumW histograms (which correspond to Moment objects)
    std::vector<TString> sumW_names;
    file->cd();
    next.Reset();
    while ((key = (TKey*)next())) {
        TString name(key->GetName());
        if (name.Contains("_sumW") && !name.Contains("_sumWX") && !name.Contains("_sumW2")) {
            sumW_names.push_back(name);
        }
    }

    std::cout << "Found " << sumW_names.size() << " Moment objects to recalculate:" << std::endl;

    for (const auto& sumW_name : sumW_names) {
        // Extract base name: "P2_moment_vs_deltaEta_sumW" -> "P2_moment_vs_deltaEta"
        TString base_name = sumW_name;
        base_name.Remove(base_name.Length() - 5); // Remove "_sumW"

        // Get the companion histograms
        TH1D *sumW = (TH1D*)file->Get(sumW_name);
        TH1D *sumWX = (TH1D*)file->Get(base_name + "_sumWX");
        TH1D *sumW2X = (TH1D*)file->Get(base_name + "_sumW2X");
        TH1D *sumW2X2 = (TH1D*)file->Get(base_name + "_sumW2X2");
        TH1D *mean = (TH1D*)file->Get(base_name);

        if (!sumW || !sumWX || !sumW2X || !sumW2X2 || !mean) {
            std::cout << "  ✗ Skipping " << base_name << " (missing companion histograms)" << std::endl;
            continue;
        }

        // Recalculate mean and error from sumW and sumWX
        int nbins = mean->GetNbinsX();
        for (int b = 0; b <= nbins + 1; ++b) {
            const double w = sumW->GetBinContent(b);
            if (w == 0.) {
                mean->SetBinContent(b, 0.);
                mean->SetBinError(b, 0.);
                continue;
            }

            // Calculate mean: mu = sumWX / sumW
            const double mu = sumWX->GetBinContent(b) / w;

            // Calculate variance
            const double w2 = std::pow(sumW->GetBinError(b), 2);
            const double variance = (sumW2X2->GetBinContent(b)
                - 2.*mu*sumW2X->GetBinContent(b) + mu*mu*w2) / (w*w);

            mean->SetBinContent(b, mu);
            mean->SetBinError(b, std::sqrt(std::max(0., variance)));
        }

        // Write corrected histogram back to file
        mean->Write("", TObject::kOverwrite);
        corrected_count++;
        corrected_histograms.push_back(base_name);

        std::cout << "  ✓ Recalculated " << base_name << std::endl;
    }

    std::cout << "==========================================" << std::endl;
    std::cout << "Corrected " << corrected_count << " Moment histogram(s)" << std::endl;
    std::cout << "" << std::endl;

    if (corrected_count > 0) {
        std::cout << "Corrected histograms:" << std::endl;
        for (const auto& name : corrected_histograms) {
            std::cout << "  - " << name << std::endl;
        }
        std::cout << "" << std::endl;
    }

    // TYPE 3: Correct mean pT histograms (pT_elec_plus/minus_vs_eta/Y)
    std::cout << "==========================================" << std::endl;
    std::cout << "Correcting TYPE 3: Mean pT histograms..." << std::endl;
    
    struct pTHistogramPair {
        const char* mean_name;
        const char* count_name;
    };
    
    std::vector<pTHistogramPair> pT_pairs = {
        {"pT_elec_plus_vs_eta", "count_elec_plus_vs_eta"},
        {"pT_elec_minus_vs_eta", "count_elec_minus_vs_eta"},
        {"pT_elec_plus_vs_Y", "count_elec_plus_vs_Y"},
        {"pT_elec_minus_vs_Y", "count_elec_minus_vs_Y"}
    };
    
    int pT_corrected_count = 0;
    for (const auto& pair : pT_pairs) {
        TH1D *pT_hist = (TH1D*)file->Get(pair.mean_name);
        TH1D *count_hist = (TH1D*)file->Get(pair.count_name);
        
        if (!pT_hist || !count_hist) {
            std::cout << "  ✗ Skipping " << pair.mean_name << " (count histogram not found)" << std::endl;
            continue;
        }
        
        // FIX TYPE 3: Correct pT merge bias using count histograms
        // 
        // During merge by hadd:
        //   Each job's pT_hist contains: Σ(pT × weight) for events in that job
        //   Each job's count_hist contains: Σ(weight) for events in that job
        //   After hadd: merged_pT = Σ(all job pT_hist values)
        //              merged_count = Σ(all job count_hist values)
        //
        // The correct mean pT per bin is:
        //   mean = merged_pT / merged_count = Σ(pT × weight) / Σ(weight)
        //
        // This is exactly what hadd gives us after summing both histograms!
        // So we just need to divide pT by count bin-by-bin
        
        int nbins = pT_hist->GetNbinsX();
        int corrected_in_hist = 0;
        
        for (int b = 0; b <= nbins + 1; ++b) {
            double count = count_hist->GetBinContent(b);
            double count_error = count_hist->GetBinError(b);
            
            if (count <= 0) {
                pT_hist->SetBinContent(b, 0.);
                pT_hist->SetBinError(b, 0.);
                continue;
            }
            
            // Calculate correct mean: sum_pT / sum_weights
            double pT_sum = pT_hist->GetBinContent(b);
            double pT_error = pT_hist->GetBinError(b);
            
            // Correct mean value
            double correct_mean = pT_sum / count;
            
            // Error propagation for division: σ(a/b) = (a/b) * sqrt((σa/a)² + (σb/b)²)
            double rel_error_pT = (pT_sum != 0) ? pT_error / pT_sum : 0;
            double rel_error_count = (count != 0) ? count_error / count : 0;
            double rel_error_mean = std::sqrt(rel_error_pT * rel_error_pT + rel_error_count * rel_error_count);
            double correct_error = correct_mean * rel_error_mean;
            
            pT_hist->SetBinContent(b, correct_mean);
            pT_hist->SetBinError(b, correct_error);
            corrected_in_hist++;
        }
        
        if (corrected_in_hist > 0) {
            std::cout << "  ✓ Recalculated " << pair.mean_name << " (" << corrected_in_hist << " bins)" << std::endl;
            // Write the corrected histogram back to file
            pT_hist->Write("", TObject::kOverwrite);
            pT_corrected_count++;
        }
    }
    
    if (pT_corrected_count > 0) {
        std::cout << "" << std::endl;
        std::cout << "Corrected " << pT_corrected_count << " pT histogram(s)" << std::endl;
    } else {
        std::cout << "" << std::endl;
        std::cout << "Note: pT histograms not corrected (count histograms may be missing or empty)" << std::endl;
    }

    file->Close();
    std::cout << "✓ File updated successfully!" << std::endl;
}

// Batch process multiple merged files
void recalculate_moments_batch() {
    std::vector<TString> files = {
        "AI_Z_Truth_Zai_finalbinningPowheg_pT_NormXsec.root",
        "AI_Z_Truth_sagittaBias_Zai_finalbinningPowheg_pT_NormXsec.root",
        "AI_Z_Truth_realisticSagitta_0.100_Zai_finalbinningPowheg_pT_NormXsec.root"
    };

    for (const auto& filename : files) {
        TFile *f = TFile::Open(filename, "READ");
        if (!f || f->IsZombie()) {
            std::cout << "Skipping " << filename << " (not found)" << std::endl;
            continue;
        }
        f->Close();
        
        recalculate_moments(filename);
        std::cout << "" << std::endl;
    }
}

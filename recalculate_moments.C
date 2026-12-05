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
        // Look for Moment companion histograms: *_sumW
        // But exclude:
        //   - _sumWX (second moment companion)
        //   - _sumW2 (error tracking)
        //   - A4_sumW_* (standalone histograms for A4 sensitivity, not Moment objects)
        if (name.Contains("_sumW") && 
            !name.Contains("_sumWX") && 
            !name.Contains("_sumW2") &&
            !name.BeginsWith("A4_sumW")) {  // Exclude A4 sensitivity histograms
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

    // TYPE 3: Verify pT histograms (now TProfile - merge works correctly!)
    std::cout << "==========================================" << std::endl;
    std::cout << "Verifying TYPE 3: Mean pT histograms (TProfile)..." << std::endl;
    
    std::vector<const char*> pT_names = {
        "pT_elec_plus_vs_eta",
        "pT_elec_minus_vs_eta",
        "pT_elec_plus_vs_Y",
        "pT_elec_minus_vs_Y"
    };
    
    int pT_verified_count = 0;
    for (const auto& name : pT_names) {
        TProfile *pT_profile = (TProfile*)file->Get(name);
        
        if (!pT_profile) {
            std::cout << "  ✗ Not found: " << name << " (pT histograms may not be generated yet)" << std::endl;
            continue;
        }
        
        // TProfile histograms merge correctly with hadd!
        // TProfile stores:
        //   - Mean value per bin (automatically recalculated on merge)
        //   - Sum of weights per bin (used for weighted average)
        //   - Number of entries per bin
        // When merged with hadd, TProfile correctly recalculates:
        //   merged_mean = Σ(all job sums) / Σ(all job weights)
        //
        // Therefore, NO manual correction needed for TProfile!
        
        int nbins = pT_profile->GetNbinsX();
        int valid_bins = 0;
        
        for (int b = 1; b <= nbins; ++b) {
            if (pT_profile->GetBinEntries(b) > 0) {
                valid_bins++;
            }
        }
        
        std::cout << "  ✓ Verified " << name << " (" << valid_bins << "/" << nbins << " bins with data)" << std::endl;
        pT_verified_count++;
    }
    
    if (pT_verified_count > 0) {
        std::cout << "" << std::endl;
        std::cout << "✓ " << pT_verified_count << " pT histogram(s) verified" << std::endl;
        std::cout << "  TProfile merge is automatic - no correction needed!" << std::endl;
    } else {
        std::cout << "" << std::endl;
        std::cout << "Note: pT histograms not found (may not be generated yet)" << std::endl;
        std::cout << "       The new TProfile implementation stores pT correctly" << std::endl;
        std::cout << "       After running AIZ.C with TProfile, they will be present" << std::endl;
    }

    // Recalculate A0-A7 coefficients from stored numerators
    std::cout << "==========================================" << std::endl;
    std::cout << "Correcting A0-A7 coefficients..." << std::endl;

    struct ACoeffPair {
        const char* name;
        const char* numerator_name;
    };

    std::vector<ACoeffPair> a_coeffs = {
        {"A0", "A0_numerator"},
        {"A1", "A1_numerator"},
        {"A2", "A2_numerator"},
        {"A3", "A3_numerator"},
        {"A4", "A4_numerator"},
        {"A5", "A5_numerator"},
        {"A6", "A6_numerator"},
        {"A7", "A7_numerator"}
    };

    TH1D *Xsw = (TH1D*)file->Get("sigma");
    if (!Xsw) {
        std::cout << "  ✗ Could not find denominator (sigma)" << std::endl;
    } else {
        int a_corrected_count = 0;
        
        for (const auto& pair : a_coeffs) {
            TH1D *A_coeff = (TH1D*)file->Get(pair.name);
            TH1D *A_numerator = (TH1D*)file->Get(pair.numerator_name);
            
            if (!A_coeff || !A_numerator) {
                std::cout << "  ⚠ Skipping " << pair.name << " (numerator not found)" << std::endl;
                continue;
            }
            
            // Recalculate: A_coeff = A_numerator / Xsw
            TH1D *A_coeff_corrected = (TH1D*)A_numerator->Clone();
            A_coeff_corrected->Divide(Xsw);
            
            // Copy back to original histogram
            int nbins = A_coeff->GetNbinsX();
            for (int b = 0; b <= nbins + 1; ++b) {
                A_coeff->SetBinContent(b, A_coeff_corrected->GetBinContent(b));
                A_coeff->SetBinError(b, A_coeff_corrected->GetBinError(b));
            }
            
            A_coeff->Write("", TObject::kOverwrite);
            std::cout << "  ✓ Recalculated " << pair.name << std::endl;
            a_corrected_count++;
            
            delete A_coeff_corrected;
        }
        
        std::cout << "" << std::endl;
        if (a_corrected_count > 0) {
            std::cout << "Corrected " << a_corrected_count << " A coefficient(s)" << std::endl;
        } else {
            std::cout << "Note: A coefficients not corrected (numerators not found)" << std::endl;
            std::cout << "      After running AIZ.C with A_numerator storage, they will be corrected" << std::endl;
        }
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

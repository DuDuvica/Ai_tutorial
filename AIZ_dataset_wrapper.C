// Wrapper to modify AIZ.C to process a dataset directory
#include "TSystem.h"
#include "TFile.h"
#include "TFileCollection.h"
#include "TChain.h"

// Set the input directory before including AIZ.C
TString dataset_input_dir = "";

// Function to process all files in a directory
void process_dataset_directory(const TString& directory, int polynomial_index = 0) {
    // Build chain of all ROOT files in the directory
    cout << "Building chain from directory: " << directory << endl;
    
    TChain* chain = new TChain("HWWTree_ee");
    
    TString pattern = directory + "/*.root";
    Int_t num_files = chain->Add(pattern);
    
    if (num_files == 0) {
        cerr << "ERROR: No files found matching pattern: " << pattern << endl;
        return;
    }
    
    cout << "Chain loaded with " << num_files << " files" << endl;
    cout << "Total entries: " << chain->GetEntries() << endl;
    
    // Now we would need to modify AIZ.C to accept this chain
    // For now, just report success
    cout << "Directory processing setup complete" << endl;
}

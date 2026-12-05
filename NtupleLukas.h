//////////////////////////////////////////////////////////
// This class has been automatically generated on
// Fri Sep 11 13:51:35 2026 by ROOT version 6.40.02
// from TTree HWWTree_ee/ZAi Tree
// found on file: /data/dust/group/atlas/zai/ntuples/CF_v23/unmerged/user.lbayer.mc16_13TeV.361106.PP8EG_AZ_Zee.NTP_CF.e3601_s3126_r10201_p4239_v23_outTree_ZAi.root/user.lbayer.38183008._000199.outTree_ZAi.root
//////////////////////////////////////////////////////////

#ifndef NtupleLukas_h
#define NtupleLukas_h

#include <TROOT.h>
#include <TChain.h>
#include <TFile.h>

// Header file for the classes stored in the TTree if any.
#include "vector"
#include "vector"

class NtupleLukas {
public :
   TTree          *fChain;   ///<!pointer to the analyzed TTree or TChain
   Int_t           fCurrent; ///<!current Tree number in a TChain

// Fixed size dimensions of array or collections stored in the TTree if any.

   // Declaration of leaf types
   Double_t        mcEventWeight;
   vector<int>     *m_mcevt_pdf_id1;
   vector<int>     *m_mcevt_pdf_id2;
   vector<double>  *m_mcevt_pdf_x1;
   vector<double>  *m_mcevt_pdf_x2;
   vector<double>  *m_mcevt_pdf_scale;
   Float_t         lepPtTruth0;
   Float_t         lepPtTruth1;
   Float_t         lepEtaTruth0;
   Float_t         lepEtaTruth1;
   Float_t         lepPhiTruth0;
   Float_t         lepPhiTruth1;
   Float_t         lepMTruth0;
   Float_t         lepMTruth1;
   Float_t         lepPtTruthDressed0;
   Float_t         lepPtTruthDressed1;
   Float_t         lepEtaTruthDressed0;
   Float_t         lepEtaTruthDressed1;
   Float_t         lepPhiTruthDressed0;
   Float_t         lepPhiTruthDressed1;
   Float_t         lepETruthDressed0;
   Float_t         lepETruthDressed1;

   // List of branches
   TBranch        *b_mcEventWeight;   ///<!
   TBranch        *b_m_mcevt_pdf_id1;   ///<!
   TBranch        *b_m_mcevt_pdf_id2;   ///<!
   TBranch        *b_m_mcevt_pdf_x1;   ///<!
   TBranch        *b_m_mcevt_pdf_x2;   ///<!
   TBranch        *b_m_mcevt_pdf_scale;   ///<!
   TBranch        *b_lepPtTruth0;   ///<!
   TBranch        *b_lepPtTruth1;   ///<!
   TBranch        *b_lepEtaTruth0;   ///<!
   TBranch        *b_lepEtaTruth1;   ///<!
   TBranch        *b_lepPhiTruth0;   ///<!
   TBranch        *b_lepPhiTruth1;   ///<!
   TBranch        *b_lepMTruth0;   ///<!
   TBranch        *b_lepMTruth1;   ///<!
   TBranch        *b_lepPtTruthDressed0;   ///<!
   TBranch        *b_lepPtTruthDressed1;   ///<!
   TBranch        *b_lepEtaTruthDressed0;   ///<!
   TBranch        *b_lepEtaTruthDressed1;   ///<!
   TBranch        *b_lepPhiTruthDressed0;   ///<!
   TBranch        *b_lepPhiTruthDressed1;   ///<!
   TBranch        *b_lepETruthDressed0;   ///<!
   TBranch        *b_lepETruthDressed1;   ///<!

   NtupleLukas(TTree *tree=0);
   virtual ~NtupleLukas();
   virtual Int_t    Cut(Long64_t entry);
   virtual Int_t    GetEntry(Long64_t entry);
   virtual Long64_t LoadTree(Long64_t entry);
   virtual void     Init(TTree *tree);
   virtual void     Loop();
   virtual bool     Notify();
   virtual void     Show(Long64_t entry = -1);
};

#endif

#ifdef NtupleLukas_cxx
NtupleLukas::NtupleLukas(TTree *tree) : fChain(0) 
{
// if parameter tree is not specified (or zero), connect the file
// used to generate this class and read the Tree.
   if (tree == 0) {
      TFile *f = (TFile*)gROOT->GetListOfFiles()->FindObject("/data/dust/group/atlas/zai/ntuples/CF_v23/unmerged/user.lbayer.mc16_13TeV.361106.PP8EG_AZ_Zee.NTP_CF.e3601_s3126_r10201_p4239_v23_outTree_ZAi.root/user.lbayer.38183008._000199.outTree_ZAi.root");
      if (!f || !f->IsOpen()) {
         f = new TFile("/data/dust/group/atlas/zai/ntuples/CF_v23/unmerged/user.lbayer.mc16_13TeV.361106.PP8EG_AZ_Zee.NTP_CF.e3601_s3126_r10201_p4239_v23_outTree_ZAi.root/user.lbayer.38183008._000199.outTree_ZAi.root");
      }
      f->GetObject("HWWTree_ee",tree);

   }
   Init(tree);
}

NtupleLukas::~NtupleLukas()
{
   if (!fChain) return;
   delete fChain->GetCurrentFile();
}

Int_t NtupleLukas::GetEntry(Long64_t entry)
{
// Read contents of entry.
   if (!fChain) return 0;
   return fChain->GetEntry(entry);
}
Long64_t NtupleLukas::LoadTree(Long64_t entry)
{
// Set the environment to read one entry
   if (!fChain) return -5;
   Long64_t centry = fChain->LoadTree(entry);
   if (centry < 0) return centry;
   if (fChain->GetTreeNumber() != fCurrent) {
      fCurrent = fChain->GetTreeNumber();
      Notify();
   }
   return centry;
}

void NtupleLukas::Init(TTree *tree)
{
   // The Init() function is called when the selector needs to initialize
   // a new tree or chain. Typically here the branch addresses and branch
   // pointers of the tree will be set.
   // It is normally not necessary to make changes to the generated
   // code, but the routine can be extended by the user if needed.

   // Set object pointer
   m_mcevt_pdf_id1 = 0;
   m_mcevt_pdf_id2 = 0;
   m_mcevt_pdf_x1 = 0;
   m_mcevt_pdf_x2 = 0;
   m_mcevt_pdf_scale = 0;
   // Set branch addresses and branch pointers
   if (!tree) return;
   fChain = tree;
   fCurrent = -1;
   fChain->SetMakeClass(1);

   fChain->SetBranchAddress("mcEventWeight", &mcEventWeight, &b_mcEventWeight);
   fChain->SetBranchAddress("m_mcevt_pdf_id1", &m_mcevt_pdf_id1, &b_m_mcevt_pdf_id1);
   fChain->SetBranchAddress("m_mcevt_pdf_id2", &m_mcevt_pdf_id2, &b_m_mcevt_pdf_id2);
   fChain->SetBranchAddress("m_mcevt_pdf_x1", &m_mcevt_pdf_x1, &b_m_mcevt_pdf_x1);
   fChain->SetBranchAddress("m_mcevt_pdf_x2", &m_mcevt_pdf_x2, &b_m_mcevt_pdf_x2);
   fChain->SetBranchAddress("m_mcevt_pdf_scale", &m_mcevt_pdf_scale, &b_m_mcevt_pdf_scale);
   fChain->SetBranchAddress("lepPtTruth0", &lepPtTruth0, &b_lepPtTruth0);
   fChain->SetBranchAddress("lepPtTruth1", &lepPtTruth1, &b_lepPtTruth1);
   fChain->SetBranchAddress("lepEtaTruth0", &lepEtaTruth0, &b_lepEtaTruth0);
   fChain->SetBranchAddress("lepEtaTruth1", &lepEtaTruth1, &b_lepEtaTruth1);
   fChain->SetBranchAddress("lepPhiTruth0", &lepPhiTruth0, &b_lepPhiTruth0);
   fChain->SetBranchAddress("lepPhiTruth1", &lepPhiTruth1, &b_lepPhiTruth1);
   fChain->SetBranchAddress("lepMTruth0", &lepMTruth0, &b_lepMTruth0);
   fChain->SetBranchAddress("lepMTruth1", &lepMTruth1, &b_lepMTruth1);
   fChain->SetBranchAddress("lepPtTruthDressed0", &lepPtTruthDressed0, &b_lepPtTruthDressed0);
   fChain->SetBranchAddress("lepPtTruthDressed1", &lepPtTruthDressed1, &b_lepPtTruthDressed1);
   fChain->SetBranchAddress("lepEtaTruthDressed0", &lepEtaTruthDressed0, &b_lepEtaTruthDressed0);
   fChain->SetBranchAddress("lepEtaTruthDressed1", &lepEtaTruthDressed1, &b_lepEtaTruthDressed1);
   fChain->SetBranchAddress("lepPhiTruthDressed0", &lepPhiTruthDressed0, &b_lepPhiTruthDressed0);
   fChain->SetBranchAddress("lepPhiTruthDressed1", &lepPhiTruthDressed1, &b_lepPhiTruthDressed1);
   fChain->SetBranchAddress("lepETruthDressed0", &lepETruthDressed0, &b_lepETruthDressed0);
   fChain->SetBranchAddress("lepETruthDressed1", &lepETruthDressed1, &b_lepETruthDressed1);
   Notify();
}

bool NtupleLukas::Notify()
{
   // The Notify() function is called when a new file is opened. This
   // can be for a new TTree in a TChain. It is normally not necessary to make changes
   // to the generated code, but the routine can be extended by the
   // user if needed. The return value is currently not used.

   return true;
}

void NtupleLukas::Show(Long64_t entry)
{
// Print contents of entry.
// If entry is not specified, print current entry
   if (!fChain) return;
   fChain->Show(entry);
}
Int_t NtupleLukas::Cut(Long64_t entry)
{
// This function may be called from Loop.
// returns  1 if entry is accepted.
// returns -1 otherwise.
   return 1;
}
#endif // #ifdef NtupleLukas_cxx

#include "MicroISA/CodeGen/AsmPrinter.h"
#include "MicroISA/CodeGen/Cleanup.h"
#include "MicroISA/CodeGen/IRTranslator.h"
#include "MicroISA/CodeGen/InstructionSelector.h"
#include "MicroISA/CodeGen/Legalizer.h"
#include "MicroISA/CodeGen/ListScheduler.h"
#include "MicroISA/CodeGen/MachineVerifier.h"
#include "MicroISA/CodeGen/Pass.h"
#include "MicroISA/CodeGen/RegisterAllocator.h"
#include "MicroISA/CodeGen/SSADestruction.h"
#include "MicroISA/MIR/Function.h"
#include "MicroISA/Support/MIRPrinter.h"

#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"
#include "llvm/IRReader/IRReader.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/SourceMgr.h"
#include "llvm/Support/raw_ostream.h"

#include <fstream>
#include <iostream>
#include <memory>

using namespace microisa;

static llvm::cl::opt<std::string> InputFile(llvm::cl::Positional,
                                            llvm::cl::desc("<input .ll>"),
                                            llvm::cl::init("-"));
static llvm::cl::opt<std::string> OutputFile("o", llvm::cl::desc("output file"),
                                             llvm::cl::init("-"));
static llvm::cl::opt<bool> DoVerify("verify",
                                    llvm::cl::desc("verify machine IR"));
static llvm::cl::opt<bool>
    PrintAfterAll("print-mir",
                  llvm::cl::desc("dump machine IR after each pass"));
static llvm::cl::opt<bool>
    NoCleanup("disable-cleanup",
              llvm::cl::desc("skip peephole and dead-code elimination"));
static llvm::cl::opt<bool>
    NoCoalesce("disable-coalescing",
               llvm::cl::desc("skip register coalescing"));

namespace {

void reportVerifier(const MachineVerifier::Result &R, const char *Stage,
                    int &Rc) {
  for (const std::string &E : R.Errors) {
    llvm::errs() << "verify(" << Stage << "): " << E << "\n";
    Rc = 1;
  }
}

int lowerFunction(const llvm::Function &F, std::ostream &Out) {
  IRTranslator::Result T = IRTranslator::translate(F);
  if (!T.ok()) {
    llvm::errs() << "microisa-llc: skipping @" << F.getName().str() << ": "
                 << T.Error << "\n";
    return 1;
  }
  MFunction &MF = *T.Func;
  int Rc = 0;

  auto Dump = [&](const char *Name, MFunction &M) {
    if (PrintAfterAll) {
      std::cerr << "# after " << Name << "\n";
      MIRPrinter::print(std::cerr, M);
    }
  };

  auto Legalize = std::make_unique<Legalizer>();
  Legalizer *LegPtr = Legalize.get();
  auto Selector = std::make_unique<InstructionSelector>();
  InstructionSelector *SelPtr = Selector.get();
  PassManager PreRA;
  PreRA.AfterEachPass = Dump;
  PreRA.add(std::move(Legalize));
  PreRA.add(std::make_unique<RegBankSelect>());
  PreRA.add(std::move(Selector));
  if (!NoCleanup) {
    PreRA.add(std::make_unique<PeepholeOptimizer>());
    PreRA.add(std::make_unique<DeadCodeElimination>());
  }
  PreRA.add(std::make_unique<SplitCriticalEdges>());
  PreRA.run(MF);
  if (LegPtr->failed()) {
    llvm::errs() << "microisa-llc: skipping @" << F.getName().str() << ": "
                 << LegPtr->error() << "\n";
    return 1;
  }
  if (SelPtr->failed()) {
    llvm::errs() << "microisa-llc: skipping @" << F.getName().str() << ": "
                 << SelPtr->error() << "\n";
    return 1;
  }
  if (DoVerify)
    reportVerifier(MachineVerifier::verify(MF, MachineVerifier::Stage::SSA),
                   "ssa", Rc);

  PassManager PostRA;
  PostRA.AfterEachPass = Dump;
  auto RA = std::make_unique<RegisterAllocator>();
  RA->setCoalescing(!NoCoalesce);
  PostRA.add(std::move(RA));
  PostRA.add(std::make_unique<PhiElimination>());
  PostRA.add(std::make_unique<ListScheduler>());
  PostRA.run(MF);
  if (DoVerify)
    reportVerifier(
        MachineVerifier::verify(MF, MachineVerifier::Stage::PostRegAlloc),
        "postra", Rc);

  AsmPrinter::print(Out, MF);
  Out << "\n";
  return Rc;
}

} // namespace

int main(int argc, char **argv) {
  llvm::cl::ParseCommandLineOptions(argc, argv, "MicroISA code generator\n");

  llvm::LLVMContext Ctx;
  llvm::SMDiagnostic Err;
  std::unique_ptr<llvm::Module> M = llvm::parseIRFile(InputFile, Err, Ctx);
  if (!M) {
    Err.print(argv[0], llvm::errs());
    return 1;
  }

  std::ofstream FileOut;
  std::ostream *Out = &std::cout;
  if (OutputFile != "-") {
    FileOut.open(OutputFile);
    if (!FileOut) {
      llvm::errs() << "microisa-llc: cannot open " << OutputFile << "\n";
      return 1;
    }
    Out = &FileOut;
  }

  *Out << "; MicroISA assembly generated from " << InputFile << "\n";
  int Rc = 0;
  for (const llvm::Function &F : *M)
    if (!F.isDeclaration())
      Rc |= lowerFunction(F, *Out);
  return Rc;
}

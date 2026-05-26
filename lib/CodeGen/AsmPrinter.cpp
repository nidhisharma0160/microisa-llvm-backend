#include "MicroISA/CodeGen/AsmPrinter.h"

#include "MicroISA/MIR/Function.h"
#include "MicroISA/MIR/GenericOpcode.h"
#include "MicroISA/Target/Opcodes.h"
#include "MicroISA/Target/Registers.h"

#include <string>
#include <unordered_set>
#include <vector>

namespace microisa {

namespace {

namespace T = llvm::MicroISA;

int alignUp(int V, int A) { return (V + A - 1) / A * A; }

std::string blockLabel(const MFunction &F, const MBasicBlock &B) {
  return ".LBB_" + F.name() + "_" + std::to_string(B.number());
}

std::string reg(const MOperand &O) { return registerName(O.reg().physicalId()); }

class Emitter {
  std::ostream &OS;
  MFunction &MF;
  std::vector<int> ObjectOffset;
  std::vector<unsigned> SavedRegs; // lr and used callee-saved, low to high
  int FrameSize = 0;

  void computeFrame() {
    int SavedArea = 0;
    if (MF.hasCalls())
      SavedRegs.push_back(abi::ReturnAddress);
    std::unordered_set<unsigned> Defined;
    for (MBasicBlock &B : MF.blocks())
      for (MInstr &I : B)
        for (const MOperand &O : I.operands())
          if (O.isDef() && O.reg().isPhysical())
            Defined.insert(O.reg().physicalId());
    for (unsigned CSR : calleeSavedGPRs())
      if (Defined.count(CSR))
        SavedRegs.push_back(CSR);
    SavedArea = static_cast<int>(SavedRegs.size()) * 4;

    int Off = SavedArea;
    for (int I = 0; I < MF.numStackObjects(); ++I) {
      ObjectOffset.push_back(Off);
      Off += alignUp(MF.stackObject(I).Size, 4);
    }
    FrameSize = alignUp(Off, 8);
  }

  void emitPrologue() {
    if (FrameSize == 0)
      return;
    OS << "\taddi sp, sp, -" << FrameSize << "\n";
    for (size_t I = 0; I < SavedRegs.size(); ++I)
      OS << "\tsw " << registerName(SavedRegs[I]) << ", " << (I * 4) << "(sp)\n";
  }

  void emitEpilogue() {
    for (size_t I = 0; I < SavedRegs.size(); ++I)
      OS << "\tlw " << registerName(SavedRegs[I]) << ", " << (I * 4) << "(sp)\n";
    if (FrameSize)
      OS << "\taddi sp, sp, " << FrameSize << "\n";
    OS << "\tret\n";
  }

  bool isFrameMem(const MInstr &I) {
    return I.numOperands() == 2 && I.operand(1).isFrameIndex();
  }

  void emitInstr(MInstr &I) {
    unsigned Op = I.opcode();

    if (Op == COPY) {
      if (I.operand(0).reg() == I.operand(1).reg())
        return; // coalesced to a self-move
      OS << "\taddi " << reg(I.operand(0)) << ", " << reg(I.operand(1))
         << ", 0\n";
      return;
    }
    if (Op == IMPLICIT_DEF)
      return;
    if (Op == G_FRAME_INDEX) {
      OS << "\taddi " << reg(I.operand(0)) << ", sp, "
         << ObjectOffset[I.operand(1).frameIndex()] << "\n";
      return;
    }
    if (Op == G_GLOBAL_VALUE) {
      OS << "\tla " << reg(I.operand(0)) << ", " << I.operand(1).symbol()
         << "\n";
      return;
    }
    if (Op == T::LW && isFrameMem(I)) {
      OS << "\tlw " << reg(I.operand(0)) << ", "
         << ObjectOffset[I.operand(1).frameIndex()] << "(sp)\n";
      return;
    }
    if (Op == T::SW && isFrameMem(I)) {
      OS << "\tsw " << reg(I.operand(0)) << ", "
         << ObjectOffset[I.operand(1).frameIndex()] << "(sp)\n";
      return;
    }
    if (Op == T::RET) {
      emitEpilogue();
      return;
    }

    const InstrDescriptor &D = describe(Op);
    switch (D.Format) {
    case InstrFormat::RType:
      OS << "\t" << D.Mnemonic << " " << reg(I.operand(0)) << ", "
         << reg(I.operand(1)) << ", " << reg(I.operand(2)) << "\n";
      break;
    case InstrFormat::IType:
      if (Op == T::LUI)
        OS << "\tlui " << reg(I.operand(0)) << ", " << I.operand(1).imm()
           << "\n";
      else
        OS << "\t" << D.Mnemonic << " " << reg(I.operand(0)) << ", "
           << reg(I.operand(1)) << ", " << I.operand(2).imm() << "\n";
      break;
    case InstrFormat::Load:
      OS << "\tlw " << reg(I.operand(0)) << ", " << I.operand(2).imm() << "("
         << reg(I.operand(1)) << ")\n";
      break;
    case InstrFormat::Store:
      OS << "\tsw " << reg(I.operand(0)) << ", " << I.operand(2).imm() << "("
         << reg(I.operand(1)) << ")\n";
      break;
    case InstrFormat::Branch:
      OS << "\t" << D.Mnemonic << " " << reg(I.operand(0)) << ", "
         << reg(I.operand(1)) << ", " << blockLabel(MF, *I.operand(2).mbb())
         << "\n";
      break;
    case InstrFormat::Jump:
      if (Op == T::CALL)
        OS << "\tcall " << I.operand(0).symbol() << "\n";
      else
        OS << "\tjmp " << blockLabel(MF, *I.operand(0).mbb()) << "\n";
      break;
    case InstrFormat::Nullary:
      OS << "\t" << D.Mnemonic << "\n";
      break;
    }
  }

public:
  Emitter(std::ostream &OS, MFunction &MF) : OS(OS), MF(MF) {}

  void run() {
    computeFrame();
    OS << "\t.globl " << MF.name() << "\n" << MF.name() << ":\n";
    emitPrologue();
    for (MBasicBlock &B : MF.blocks()) {
      OS << blockLabel(MF, B) << ":\n";
      for (MInstr &I : B)
        emitInstr(I);
    }
  }
};

} // namespace

void AsmPrinter::print(std::ostream &OS, MFunction &F) { Emitter(OS, F).run(); }

} // namespace microisa

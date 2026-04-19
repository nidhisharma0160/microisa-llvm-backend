#include "MicroISA/Support/MIRPrinter.h"

#include "MicroISA/MIR/Function.h"
#include "MicroISA/MIR/InstrProperties.h"
#include "MicroISA/Target/Registers.h"

namespace microisa {

void MIRPrinter::printOperand(std::ostream &OS, const MOperand &O) {
  switch (O.kind()) {
  case MOperand::Kind::Register:
    if (O.reg().isVirtual())
      OS << "%" << O.reg().virtualIndex();
    else if (O.reg().isPhysical())
      OS << "$" << registerName(O.reg().physicalId());
    else
      OS << "$noreg";
    if (O.isKill())
      OS << "<kill>";
    break;
  case MOperand::Kind::Immediate:
    OS << O.imm();
    break;
  case MOperand::Kind::BasicBlock:
    OS << "bb." << O.mbb()->number();
    break;
  case MOperand::Kind::FrameIndex:
    OS << "fi#" << O.frameIndex();
    break;
  case MOperand::Kind::Symbol:
    OS << "@" << O.symbol();
    break;
  }
}

void MIRPrinter::printInstr(std::ostream &OS, const MInstr &I) {
  bool AnyDef = false;
  for (const MOperand &O : I.operands()) {
    if (!O.isDef())
      continue;
    OS << (AnyDef ? ", " : "");
    printOperand(OS, O);
    AnyDef = true;
  }
  if (AnyDef)
    OS << " = ";
  OS << mnemonic(I.opcode());
  bool First = true;
  for (const MOperand &O : I.operands()) {
    if (O.isDef())
      continue;
    OS << (First ? " " : ", ");
    printOperand(OS, O);
    First = false;
  }
}

void MIRPrinter::print(std::ostream &OS, const MBasicBlock &B) {
  OS << "bb." << B.number();
  if (!B.label().empty())
    OS << " (" << B.label() << ")";
  if (!B.predecessors().empty()) {
    OS << " ; preds:";
    for (const MBasicBlock *P : B.predecessors())
      OS << " bb." << P->number();
  }
  OS << "\n";
  for (const MInstr &I : B) {
    OS << "  ";
    printInstr(OS, I);
    OS << "\n";
  }
}

void MIRPrinter::print(std::ostream &OS, const MFunction &F) {
  OS << "function " << F.name() << " {\n";
  for (const MBasicBlock &B : F.blocks())
    print(OS, B);
  OS << "}\n";
}

} // namespace microisa

#include "MicroISA/CodeGen/Cleanup.h"

#include "MicroISA/MIR/Function.h"
#include "MicroISA/MIR/GenericOpcode.h"
#include "MicroISA/MIR/InstrProperties.h"
#include "MicroISA/Target/Opcodes.h"
#include "MicroISA/Target/Registers.h"

#include <unordered_map>

namespace microisa {

namespace {

namespace T = llvm::MicroISA;

bool isZero(const MOperand &O) {
  return O.isReg() && O.reg().isPhysical() && O.reg().physicalId() == abi::Zero;
}

std::unordered_map<Register, unsigned> useCounts(MFunction &F) {
  std::unordered_map<Register, unsigned> Count;
  for (MBasicBlock &B : F.blocks())
    for (MInstr &I : B)
      for (const MOperand &O : I.operands())
        if (O.isUse() && O.reg().isVirtual())
          ++Count[O.reg()];
  return Count;
}

// A single virtual-register definition with no physical defs and no side
// effect is removable when unused.
bool isTrivialDef(const MInstr &I) {
  if (hasSideEffects(I.opcode()))
    return false;
  unsigned Defs = 0;
  for (const MOperand &O : I.operands()) {
    if (!O.isDef())
      continue;
    if (O.reg().isPhysical())
      return false;
    ++Defs;
  }
  return Defs == 1;
}

} // namespace

bool DeadCodeElimination::run(MFunction &F) {
  bool ChangedAny = false;
  for (;;) {
    auto Count = useCounts(F);
    bool Changed = false;
    for (MBasicBlock &B : F.blocks())
      for (auto It = B.begin(); It != B.end();) {
        if (isTrivialDef(*It) && Count[It->definedReg()] == 0) {
          It = B.erase(It);
          ++Removed;
          Changed = true;
        } else {
          ++It;
        }
      }
    ChangedAny |= Changed;
    if (!Changed)
      break;
  }
  return ChangedAny;
}

bool PeepholeOptimizer::run(MFunction &F) {
  std::unordered_map<Register, Register> Repl;

  auto copySource = [](const MInstr &I) -> Register {
    unsigned Op = I.opcode();
    if (Op == COPY && I.operand(1).reg().isVirtual())
      return I.operand(1).reg();
    if (Op == T::ADDI && I.operand(1).reg().isVirtual() &&
        I.operand(2).isImm() && I.operand(2).imm() == 0)
      return I.operand(1).reg();
    if ((Op == T::ADD || Op == T::OR)) {
      if (isZero(I.operand(2)) && I.operand(1).reg().isVirtual())
        return I.operand(1).reg();
      if (isZero(I.operand(1)) && I.operand(2).reg().isVirtual())
        return I.operand(2).reg();
    }
    return NoRegister;
  };

  for (MBasicBlock &B : F.blocks())
    for (MInstr &I : B) {
      Register Dst = I.definedReg();
      if (!Dst.isVirtual())
        continue;
      Register Src = copySource(I);
      if (Src.isValid())
        Repl[Dst] = Src;
    }

  auto resolve = [&](Register R) {
    while (Repl.count(R))
      R = Repl[R];
    return R;
  };

  bool Changed = false;
  for (MBasicBlock &B : F.blocks())
    for (MInstr &I : B)
      for (MOperand &O : I.operands())
        if (O.isUse() && O.reg().isVirtual()) {
          Register R = resolve(O.reg());
          if (R != O.reg()) {
            O.setReg(R);
            Changed = true;
          }
        }
  return Changed;
}

} // namespace microisa

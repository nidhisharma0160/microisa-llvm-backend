#include "MicroISA/CodeGen/MachineVerifier.h"

#include "MicroISA/Analysis/DominatorTree.h"
#include "MicroISA/MIR/Function.h"
#include "MicroISA/MIR/GenericOpcode.h"
#include "MicroISA/MIR/InstrProperties.h"

#include <unordered_map>

namespace microisa {

namespace {

struct DefInfo {
  const MBasicBlock *Block = nullptr;
  unsigned Index = 0;
  unsigned Count = 0;
};

std::string regName(Register R) {
  return R.isVirtual() ? "%" + std::to_string(R.virtualIndex())
                       : "$phys" + std::to_string(R.raw());
}

} // namespace

MachineVerifier::Result MachineVerifier::verify(MFunction &F, Stage S) {
  Result R;
  const bool SSA = S == Stage::SSA;

  DominatorTree DT;
  DT.compute(F);

  // Collect virtual-register definitions.
  std::unordered_map<Register, DefInfo> Defs;
  for (MBasicBlock &B : F.blocks()) {
    unsigned Idx = 0;
    for (MInstr &I : B) {
      for (const MOperand &O : I.operands())
        if (O.isDef() && O.reg().isVirtual()) {
          DefInfo &D = Defs[O.reg()];
          if (D.Count == 0) {
            D.Block = &B;
            D.Index = Idx;
          }
          ++D.Count;
        }
      ++Idx;
    }
  }

  if (SSA)
    for (auto &[Reg, D] : Defs)
      if (D.Count > 1)
        R.Errors.push_back(regName(Reg) + " defined " +
                           std::to_string(D.Count) + " times (not SSA)");

  for (MBasicBlock &B : F.blocks()) {
    // Terminators must be trailing.
    bool SawTerminator = false;
    for (MInstr &I : B) {
      if (SawTerminator && !isTerminator(I))
        R.Errors.push_back("bb." + std::to_string(B.number()) +
                           ": instruction after terminator");
      if (isTerminator(I))
        SawTerminator = true;
    }

    unsigned Idx = 0;
    for (MInstr &I : B) {
      if (S == Stage::PostRegAlloc) {
        for (const MOperand &O : I.operands())
          if (O.isReg() && O.reg().isVirtual())
            R.Errors.push_back("bb." + std::to_string(B.number()) +
                               ": virtual register " + regName(O.reg()) +
                               " survived register allocation");
        ++Idx;
        continue;
      }

      if (I.opcode() == PHI) {
        if ((I.numOperands() % 2) != 1)
          R.Errors.push_back("bb." + std::to_string(B.number()) +
                             ": malformed PHI operand count");
        for (unsigned J = 1; J + 1 < I.numOperands(); J += 2) {
          const MOperand &Use = I.operand(J);
          const MOperand &Pred = I.operand(J + 1);
          if (!Pred.isMBB()) {
            R.Errors.push_back("PHI operand " + std::to_string(J + 1) +
                               " is not a block reference");
            continue;
          }
          if (Use.isReg() && Use.reg().isVirtual()) {
            auto It = Defs.find(Use.reg());
            if (It == Defs.end())
              R.Errors.push_back("PHI uses undefined " + regName(Use.reg()));
            else if (!DT.dominates(It->second.Block, Pred.mbb()))
              R.Errors.push_back("PHI input " + regName(Use.reg()) +
                                 " does not dominate predecessor bb." +
                                 std::to_string(Pred.mbb()->number()));
          }
        }
        ++Idx;
        continue;
      }

      for (const MOperand &O : I.operands()) {
        if (!O.isUse() || !O.reg().isVirtual())
          continue;
        auto It = Defs.find(O.reg());
        if (It == Defs.end()) {
          R.Errors.push_back("use of undefined " + regName(O.reg()) + " in bb." +
                             std::to_string(B.number()));
          continue;
        }
        const DefInfo &D = It->second;
        if (D.Block == &B) {
          if (D.Index >= Idx)
            R.Errors.push_back(regName(O.reg()) +
                               " used before its definition in bb." +
                               std::to_string(B.number()));
        } else if (!DT.dominates(D.Block, &B)) {
          R.Errors.push_back("definition of " + regName(O.reg()) +
                             " does not dominate use in bb." +
                             std::to_string(B.number()));
        }
      }
      ++Idx;
    }
  }

  return R;
}

} // namespace microisa

#include "MicroISA/Analysis/Liveness.h"

#include "MicroISA/MIR/BasicBlock.h"
#include "MicroISA/MIR/Function.h"
#include "MicroISA/MIR/GenericOpcode.h"

namespace microisa {

namespace {
const RegisterSet EmptySet{};
}

void Liveness::markUpward(const MBasicBlock *B, Register V) {
  auto Def = DefBlock.find(V);
  if (Def != DefBlock.end() && Def->second == B)
    return; // reached the defining block; live range starts here
  if (!LiveInSets[B].insert(V).second)
    return; // already processed for this variable
  for (const MBasicBlock *P : B->predecessors()) {
    LiveOutSets[P].insert(V);
    markUpward(P, V);
  }
}

void Liveness::compute(MFunction &F) {
  LiveInSets.clear();
  LiveOutSets.clear();
  DefBlock.clear();

  for (MBasicBlock &B : F.blocks())
    for (MInstr &I : B)
      for (const MOperand &O : I.operands())
        if (O.isDef() && O.reg().isVirtual())
          DefBlock[O.reg()] = &B;

  for (MBasicBlock &B : F.blocks()) {
    for (MInstr &I : B) {
      if (I.opcode() == PHI) {
        // Operands: def, then (use, predecessor-block) pairs.
        for (unsigned Idx = 1; Idx + 1 < I.numOperands(); Idx += 2) {
          const MOperand &Use = I.operand(Idx);
          const MOperand &Pred = I.operand(Idx + 1);
          if (!Use.isReg() || !Use.reg().isVirtual() || !Pred.isMBB())
            continue;
          const MBasicBlock *P = Pred.mbb();
          LiveOutSets[P].insert(Use.reg());
          markUpward(P, Use.reg());
        }
        continue;
      }
      for (const MOperand &O : I.operands())
        if (O.isUse() && O.reg().isVirtual())
          markUpward(&B, O.reg());
    }
  }
}

const RegisterSet &Liveness::liveIn(const MBasicBlock *B) const {
  auto It = LiveInSets.find(B);
  return It == LiveInSets.end() ? EmptySet : It->second;
}

const RegisterSet &Liveness::liveOut(const MBasicBlock *B) const {
  auto It = LiveOutSets.find(B);
  return It == LiveOutSets.end() ? EmptySet : It->second;
}

bool Liveness::isLiveIn(const MBasicBlock *B, Register V) const {
  return liveIn(B).count(V) != 0;
}

bool Liveness::isLiveOut(const MBasicBlock *B, Register V) const {
  return liveOut(B).count(V) != 0;
}

} // namespace microisa

#include "MicroISA/CodeGen/SSADestruction.h"

#include "MicroISA/MIR/Function.h"
#include "MicroISA/MIR/GenericOpcode.h"
#include "MicroISA/MIR/InstrProperties.h"
#include "MicroISA/Target/Opcodes.h"

#include <utility>
#include <vector>

namespace microisa {

bool SplitCriticalEdges::run(MFunction &F) {
  std::vector<std::pair<MBasicBlock *, MBasicBlock *>> Critical;
  for (MBasicBlock &P : F.blocks())
    if (P.successors().size() > 1)
      for (MBasicBlock *S : P.successors())
        if (S->predecessors().size() > 1)
          Critical.push_back({&P, S});

  for (auto [P, S] : Critical) {
    MBasicBlock *N = F.createBlock("crit");
    N->addSuccessor(S);
    P->replaceSuccessor(S, N);
    for (MInstr &I : *P)
      for (MOperand &O : I.operands())
        if (O.isMBB() && O.mbb() == S)
          O.setMBB(N);
    N->append(MInstr(llvm::MicroISA::JMP).addMBB(S));
    for (MInstr &I : *S) {
      if (I.opcode() != PHI)
        continue;
      for (MOperand &O : I.operands())
        if (O.isMBB() && O.mbb() == P)
          O.setMBB(N);
    }
  }
  return !Critical.empty();
}

bool PhiElimination::run(MFunction &F) {
  bool Changed = false;
  for (MBasicBlock &B : F.blocks()) {
    std::vector<MInstr *> Phis;
    for (MInstr &I : B)
      if (I.opcode() == PHI)
        Phis.push_back(&I);

    for (MInstr *Phi : Phis) {
      Register Def = Phi->operand(0).reg();
      for (unsigned K = 1; K + 1 < Phi->numOperands(); K += 2) {
        Register In = Phi->operand(K).reg();
        MBasicBlock *Pred = Phi->operand(K + 1).mbb();
        if (In == Def)
          continue;
        auto Term = Pred->firstTerminator(
            [](const MInstr &I) { return isTerminator(I.opcode()); });
        Pred->insert(Term, MInstr(COPY).addDef(Def).addUse(In));
      }
    }

    for (auto It = B.begin(); It != B.end();)
      It = (It->opcode() == PHI) ? B.erase(It) : std::next(It);
    Changed |= !Phis.empty();
  }
  return Changed;
}

} // namespace microisa

#include "MicroISA/CodeGen/RegisterAllocator.h"

#include "MicroISA/Analysis/Liveness.h"
#include "MicroISA/MIR/Function.h"
#include "MicroISA/MIR/GenericOpcode.h"
#include "MicroISA/MIR/InstrProperties.h"
#include "MicroISA/Target/Opcodes.h"
#include "MicroISA/Target/Registers.h"

#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace microisa {

namespace {

namespace T = llvm::MicroISA;

using RegSet = std::unordered_set<Register>;

class Allocator {
  MFunction &MF;
  bool Coalesce;
  std::unordered_map<Register, RegSet> Interfere;
  std::unordered_map<Register, std::unordered_set<unsigned>> Forbidden;
  std::unordered_map<Register, unsigned> Color;
  std::unordered_map<Register, int> SpillSlot;
  RegSet SpillTemp; // reload/store temporaries; never spilled again
  std::unordered_map<Register, unsigned> PhysHint;
  std::unordered_map<Register, std::vector<Register>> CopyPartner;
  RegSet PhiRelated;
  unsigned SpillEvents = 0;

  void reset() {
    Interfere.clear();
    Forbidden.clear();
    Color.clear();
    PhysHint.clear();
    CopyPartner.clear();
    PhiRelated.clear();
  }

  void computeCopyHints() {
    for (MBasicBlock &B : MF.blocks())
      for (MInstr &I : B) {
        if (I.opcode() != COPY)
          continue;
        Register D = I.operand(0).reg(), S = I.operand(1).reg();
        if (D.isVirtual() && S.isPhysical() && isAllocatableReg(S.physicalId()))
          PhysHint[D] = S.physicalId();
        else if (S.isVirtual() && D.isPhysical() &&
                 isAllocatableReg(D.physicalId()))
          PhysHint[S] = D.physicalId();
        else if (D.isVirtual() && S.isVirtual()) {
          CopyPartner[D].push_back(S);
          CopyPartner[S].push_back(D);
        }
      }
  }

  void note(Register V) {
    if (V.isVirtual())
      Interfere.try_emplace(V);
  }

  void addEdge(Register A, Register B) {
    if (A != B) {
      Interfere[A].insert(B);
      Interfere[B].insert(A);
    }
  }

  void buildInterference() {
    Liveness LV;
    LV.compute(MF);
    if (Coalesce)
      computeCopyHints();

    for (MBasicBlock &B : MF.blocks())
      for (MInstr &I : B) {
        bool Phi = I.opcode() == PHI;
        for (const MOperand &O : I.operands())
          if (O.isReg() && O.reg().isVirtual()) {
            note(O.reg());
            if (Phi)
              PhiRelated.insert(O.reg());
          }
      }

    for (MBasicBlock &B : MF.blocks()) {
      RegSet LiveV = LV.liveOut(&B);
      std::unordered_set<unsigned> LivePhys;

      for (auto It = B.instructions().rbegin(); It != B.instructions().rend();
           ++It) {
        MInstr &I = *It;
        const bool Phi = I.opcode() == PHI;

        std::vector<Register> DefsV, UsesV;
        std::vector<unsigned> DefsP, UsesP;
        for (const MOperand &O : I.operands()) {
          if (!O.isReg())
            continue;
          if (O.isDef()) {
            if (O.reg().isVirtual()) DefsV.push_back(O.reg());
            else if (O.reg().isPhysical()) DefsP.push_back(O.reg().physicalId());
          } else if (!Phi) {
            if (O.reg().isVirtual()) UsesV.push_back(O.reg());
            else if (O.reg().isPhysical()) UsesP.push_back(O.reg().physicalId());
          }
        }

        for (Register D : DefsV) {
          for (Register V : LiveV)
            addEdge(D, V);
          for (Register D2 : DefsV)
            addEdge(D, D2);
          for (unsigned P : LivePhys)
            Forbidden[D].insert(P);
        }

        if (isCall(I))
          for (Register V : LiveV)
            for (unsigned P : callerSavedGPRs())
              Forbidden[V].insert(P);

        for (Register D : DefsV) LiveV.erase(D);
        for (unsigned P : DefsP) LivePhys.erase(P);
        for (Register U : UsesV) LiveV.insert(U);
        for (unsigned P : UsesP) LivePhys.insert(P);

        for (Register V : LiveV)
          for (unsigned P : LivePhys)
            Forbidden[V].insert(P);
      }
    }
  }

  std::vector<Register> spillOrColor() {
    // SSA interference graphs are chordal, so coloring in definition order (a
    // perfect elimination order) needs exactly max-pressure colors.
    std::unordered_map<Register, unsigned> DefSeq;
    unsigned Seq = 0;
    for (MBasicBlock &B : MF.blocks())
      for (MInstr &I : B) {
        for (const MOperand &O : I.operands())
          if (O.isDef() && O.reg().isVirtual())
            DefSeq[O.reg()] = Seq;
        ++Seq;
      }

    std::vector<Register> Order;
    Order.reserve(Interfere.size());
    for (auto &[V, Adj] : Interfere)
      Order.push_back(V);
    std::sort(Order.begin(), Order.end(), [&](Register A, Register B) {
      unsigned SA = DefSeq.count(A) ? DefSeq[A] : 0;
      unsigned SB = DefSeq.count(B) ? DefSeq[B] : 0;
      return SA != SB ? SA < SB : A.raw() < B.raw();
    });

    std::vector<Register> Uncolored;
    for (Register V : Order) {
      std::unordered_set<unsigned> Used = Forbidden[V];
      for (Register N : Interfere[V]) {
        auto C = Color.find(N);
        if (C != Color.end())
          Used.insert(C->second);
      }
      auto usable = [&](unsigned P) {
        return P && isAllocatableReg(P) && !Used.count(P);
      };
      unsigned Pick = 0;
      auto Hint = PhysHint.find(V); // prefer the copy-related register
      if (Hint != PhysHint.end() && usable(Hint->second))
        Pick = Hint->second;
      if (!Pick)
        for (Register Partner : CopyPartner[V]) {
          auto C = Color.find(Partner);
          if (C != Color.end() && usable(C->second)) {
            Pick = C->second;
            break;
          }
        }
      if (!Pick)
        for (unsigned P : gprAllocationOrder())
          if (!Used.count(P)) {
            Pick = P;
            break;
          }
      if (Pick)
        Color[V] = Pick;
      else
        Uncolored.push_back(V);
    }
    return Uncolored;
  }

  int slotFor(Register V) {
    auto It = SpillSlot.find(V);
    if (It != SpillSlot.end())
      return It->second;
    int S = MF.createStackObject(4, 4);
    SpillSlot[V] = S;
    return S;
  }

  void spill(Register V) {
    int Slot = slotFor(V);
    ++SpillEvents;
    for (MBasicBlock &B : MF.blocks()) {
      std::list<MInstr> Rebuilt;
      for (MInstr &I : B) {
        bool Uses = false, Defs = false;
        for (const MOperand &O : I.operands())
          if (O.isReg() && O.reg() == V)
            (O.isDef() ? Defs : Uses) = true;
        Register Reload, Store;
        if (Uses) {
          Reload = MF.createVirtualRegister(T::GPRRegClassID);
          SpillTemp.insert(Reload);
        }
        if (Defs) {
          Store = MF.createVirtualRegister(T::GPRRegClassID);
          SpillTemp.insert(Store);
        }
        for (MOperand &O : I.operands())
          if (O.isReg() && O.reg() == V)
            O.setReg(O.isDef() ? Store : Reload);
        if (Uses)
          Rebuilt.push_back(MInstr(T::LW).addDef(Reload).addFrameIndex(Slot));
        Rebuilt.push_back(std::move(I));
        if (Defs)
          Rebuilt.push_back(MInstr(T::SW).addUse(Store).addFrameIndex(Slot));
      }
      for (MInstr &I : Rebuilt)
        I.setParent(&B);
      B.instructions() = std::move(Rebuilt);
    }
  }

  void rewrite() {
    for (MBasicBlock &B : MF.blocks())
      for (MInstr &I : B)
        for (MOperand &O : I.operands())
          if (O.isReg() && O.reg().isVirtual())
            O.setReg(Register::physical(Color.at(O.reg())));
  }

public:
  Allocator(MFunction &MF, bool Coalesce) : MF(MF), Coalesce(Coalesce) {}

  unsigned run() {
    SpillTemp.clear();
    for (unsigned Iter = 0; Iter < 64; ++Iter) {
      reset();
      buildInterference();
      std::vector<Register> Uncolored = spillOrColor();
      if (Uncolored.empty()) {
        rewrite();
        return SpillEvents;
      }
      // Spill the longest-lived values (highest interference degree): those
      // live across the pressure point, so each spill lowers peak pressure.
      // Reload temporaries and PHI-web registers are not spill candidates.
      std::vector<Register> Cands;
      for (auto &[V, Adj] : Interfere)
        if (!SpillTemp.count(V) && !PhiRelated.count(V))
          Cands.push_back(V);
      std::sort(Cands.begin(), Cands.end(), [&](Register A, Register B) {
        return Interfere[A].size() > Interfere[B].size();
      });
      if (Cands.empty())
        break; // no further progress possible
      size_t Need = std::min(Uncolored.size(), Cands.size());
      for (size_t I = 0; I < Need; ++I)
        spill(Cands[I]);
    }
    return SpillEvents;
  }
};

} // namespace

bool RegisterAllocator::run(MFunction &F) {
  Spilled = Allocator(F, Coalesce).run();
  return true;
}

} // namespace microisa

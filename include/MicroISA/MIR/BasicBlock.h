#ifndef MICROISA_MIR_BASICBLOCK_H
#define MICROISA_MIR_BASICBLOCK_H

#include "MicroISA/MIR/Instruction.h"

#include <algorithm>
#include <list>
#include <string>
#include <vector>

namespace microisa {

class MFunction;

/// A machine basic block: an ordered instruction list plus CFG edges.
/// Instructions live in a std::list so passes may insert and erase without
/// invalidating references held elsewhere (e.g. schedule or liveness state).
class MBasicBlock {
  unsigned Number;
  std::string Label;
  MFunction *Parent;
  std::list<MInstr> Insts;
  std::vector<MBasicBlock *> Preds;
  std::vector<MBasicBlock *> Succs;

public:
  MBasicBlock(unsigned Number, std::string Label, MFunction *Parent)
      : Number(Number), Label(std::move(Label)), Parent(Parent) {}

  unsigned number() const { return Number; }
  const std::string &label() const { return Label; }
  MFunction *parent() const { return Parent; }

  using iterator = std::list<MInstr>::iterator;
  using const_iterator = std::list<MInstr>::const_iterator;
  iterator begin() { return Insts.begin(); }
  iterator end() { return Insts.end(); }
  const_iterator begin() const { return Insts.begin(); }
  const_iterator end() const { return Insts.end(); }
  std::list<MInstr> &instructions() { return Insts; }
  const std::list<MInstr> &instructions() const { return Insts; }
  bool empty() const { return Insts.empty(); }
  unsigned size() const { return Insts.size(); }

  MInstr &append(MInstr I) {
    I.setParent(this);
    Insts.push_back(std::move(I));
    return Insts.back();
  }
  iterator insert(iterator Pos, MInstr I) {
    I.setParent(this);
    return Insts.insert(Pos, std::move(I));
  }
  iterator erase(iterator Pos) { return Insts.erase(Pos); }

  const std::vector<MBasicBlock *> &predecessors() const { return Preds; }
  const std::vector<MBasicBlock *> &successors() const { return Succs; }

  void addSuccessor(MBasicBlock *S) {
    Succs.push_back(S);
    S->Preds.push_back(this);
  }

  /// Redirect the edge this->Old to this->New, updating both predecessor lists.
  void replaceSuccessor(MBasicBlock *Old, MBasicBlock *New) {
    for (MBasicBlock *&S : Succs)
      if (S == Old)
        S = New;
    auto &OP = Old->Preds;
    OP.erase(std::remove(OP.begin(), OP.end(), this), OP.end());
    New->Preds.push_back(this);
  }

  /// First terminator in the block, or end() if the block falls through.
  iterator firstTerminator(bool (*IsTerminator)(const MInstr &)) {
    return std::find_if(begin(), end(),
                        [&](const MInstr &I) { return IsTerminator(I); });
  }
};

} // namespace microisa

#endif

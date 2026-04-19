#ifndef MICROISA_ANALYSIS_LIVENESS_H
#define MICROISA_ANALYSIS_LIVENESS_H

#include "MicroISA/MIR/Register.h"

#include <unordered_map>
#include <unordered_set>

namespace microisa {

class MFunction;
class MBasicBlock;

using RegisterSet = std::unordered_set<Register>;

/// Virtual-register liveness for SSA machine IR, computed by the path-based
/// algorithm: each use is traced backward through the CFG to its (single,
/// dominating) definition. PHI operands are treated as uses at the end of the
/// corresponding predecessor block.
class Liveness {
  std::unordered_map<const MBasicBlock *, RegisterSet> LiveInSets;
  std::unordered_map<const MBasicBlock *, RegisterSet> LiveOutSets;
  std::unordered_map<Register, const MBasicBlock *> DefBlock;

  void markUpward(const MBasicBlock *B, Register V);

public:
  void compute(MFunction &F);

  const RegisterSet &liveIn(const MBasicBlock *B) const;
  const RegisterSet &liveOut(const MBasicBlock *B) const;
  bool isLiveIn(const MBasicBlock *B, Register V) const;
  bool isLiveOut(const MBasicBlock *B, Register V) const;
};

} // namespace microisa

#endif

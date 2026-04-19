#ifndef MICROISA_ANALYSIS_DOMINATORTREE_H
#define MICROISA_ANALYSIS_DOMINATORTREE_H

#include <unordered_map>

namespace microisa {

class MFunction;
class MBasicBlock;

/// Immediate-dominator tree over the reachable CFG, built with the
/// Cooper-Harvey-Kennedy iterative algorithm on reverse postorder.
class DominatorTree {
  const MBasicBlock *Entry = nullptr;
  std::unordered_map<const MBasicBlock *, const MBasicBlock *> IDom;
  std::unordered_map<const MBasicBlock *, unsigned> PostorderNum;

public:
  void compute(MFunction &F);

  bool isReachable(const MBasicBlock *B) const { return IDom.count(B) != 0; }
  const MBasicBlock *immediateDominator(const MBasicBlock *B) const;

  /// True if A dominates B (every path from entry to B passes through A).
  bool dominates(const MBasicBlock *A, const MBasicBlock *B) const;
};

} // namespace microisa

#endif

#ifndef MICROISA_CODEGEN_SSADESTRUCTION_H
#define MICROISA_CODEGEN_SSADESTRUCTION_H

#include "MicroISA/CodeGen/Pass.h"

namespace microisa {

/// Splits critical edges so PHI copies can be placed on single-successor
/// blocks. Runs before register allocation.
class SplitCriticalEdges : public Pass {
public:
  const char *name() const override { return "split-critical-edges"; }
  bool run(MFunction &F) override;
};

/// Replaces PHIs with copies at the end of the corresponding predecessors.
/// Runs after register allocation (operands are physical).
class PhiElimination : public Pass {
public:
  const char *name() const override { return "phi-elimination"; }
  bool run(MFunction &F) override;
};

} // namespace microisa

#endif

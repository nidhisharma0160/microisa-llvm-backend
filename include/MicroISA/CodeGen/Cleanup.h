#ifndef MICROISA_CODEGEN_CLEANUP_H
#define MICROISA_CODEGEN_CLEANUP_H

#include "MicroISA/CodeGen/Pass.h"

namespace microisa {

/// Removes instructions whose only effect is an unused virtual-register
/// definition. Iterates to a fixpoint over the SSA CFG.
class DeadCodeElimination : public Pass {
  unsigned Removed = 0;

public:
  const char *name() const override { return "dead-code-elimination"; }
  bool run(MFunction &F) override;
  unsigned removedCount() const { return Removed; }
};

/// Copy propagation and identity folding: rewrites uses through virtual-to-
/// virtual copies and treats `add rd, rs, zero` / `addi rd, rs, 0` as copies,
/// leaving the now-dead definitions for DCE.
class PeepholeOptimizer : public Pass {
public:
  const char *name() const override { return "peephole"; }
  bool run(MFunction &F) override;
};

} // namespace microisa

#endif

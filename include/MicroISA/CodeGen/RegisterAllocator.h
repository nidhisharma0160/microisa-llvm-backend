#ifndef MICROISA_CODEGEN_REGISTERALLOCATOR_H
#define MICROISA_CODEGEN_REGISTERALLOCATOR_H

#include "MicroISA/CodeGen/Pass.h"

namespace microisa {

/// Greedy graph-coloring allocator. Interference comes from SSA liveness;
/// call sites clobber caller-saved registers, and physical-register operands
/// (ABI boundaries) constrain colors. Values that do not fit are spilled to
/// the stack and allocation is retried.
class RegisterAllocator : public Pass {
  unsigned Spilled = 0;
  bool Coalesce = true;

public:
  const char *name() const override { return "register-allocation"; }
  bool run(MFunction &F) override;

  void setCoalescing(bool V) { Coalesce = V; }
  unsigned spilledCount() const { return Spilled; }
};

} // namespace microisa

#endif

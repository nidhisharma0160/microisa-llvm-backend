#ifndef MICROISA_CODEGEN_LISTSCHEDULER_H
#define MICROISA_CODEGEN_LISTSCHEDULER_H

#include "MicroISA/CodeGen/Pass.h"

namespace microisa {

class MBasicBlock;

/// Latency-aware list scheduler. Within each call/terminator-delimited region
/// it builds a dependence DAG (RAW/WAR/WAW plus conservative memory ordering)
/// and reorders by critical-path priority to hide load and multiply latency.
class ListScheduler : public Pass {
public:
  const char *name() const override { return "list-scheduler"; }
  bool run(MFunction &F) override;

  /// Modeled issue cycles for a block under its current order, using the
  /// per-opcode latency model. Exposed for measurement and tests.
  static unsigned modeledCycles(const MBasicBlock &B);
};

} // namespace microisa

#endif

#ifndef MICROISA_CODEGEN_INSTRUCTIONSELECTOR_H
#define MICROISA_CODEGEN_INSTRUCTIONSELECTOR_H

#include "MicroISA/CodeGen/Pass.h"

#include <string>

namespace microisa {

/// Lowers generic machine IR to MicroISA target instructions: materializes
/// constants (ADDI or LUI+ORI), fuses icmp+branch into compare-branches,
/// and selects arithmetic, memory, and control-flow opcodes. Remains in SSA.
class InstructionSelector : public Pass {
  std::string Error;

public:
  const char *name() const override { return "instruction-select"; }
  bool run(MFunction &F) override;

  bool failed() const { return !Error.empty(); }
  const std::string &error() const { return Error; }
};

} // namespace microisa

#endif

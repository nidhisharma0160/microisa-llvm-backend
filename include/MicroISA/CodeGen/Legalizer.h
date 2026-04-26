#ifndef MICROISA_CODEGEN_LEGALIZER_H
#define MICROISA_CODEGEN_LEGALIZER_H

#include "MicroISA/CodeGen/Pass.h"

#include <string>

namespace microisa {

/// Verifies that only the target-legal generic opcode set survives translation.
/// The uniform i32/pointer type system means legalization is a gate here; the
/// widen/narrow/lower extension point lives in this pass.
class Legalizer : public Pass {
  std::string Error;

public:
  const char *name() const override { return "legalizer"; }
  bool run(MFunction &F) override;
  bool failed() const { return !Error.empty(); }
  const std::string &error() const { return Error; }
};

/// Assigns register banks. MicroISA exposes a single allocatable GPR bank, so
/// this confirms every virtual register is GPR-classed.
class RegBankSelect : public Pass {
public:
  const char *name() const override { return "regbank-select"; }
  bool run(MFunction &F) override;
};

} // namespace microisa

#endif

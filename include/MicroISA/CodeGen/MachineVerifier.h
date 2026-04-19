#ifndef MICROISA_CODEGEN_MACHINEVERIFIER_H
#define MICROISA_CODEGEN_MACHINEVERIFIER_H

#include <string>
#include <vector>

namespace microisa {

class MFunction;

/// Structural checker for machine IR. In the SSA stage it enforces single
/// definitions, def-dominates-use, well-formed PHIs, and trailing terminators;
/// after allocation it verifies no virtual registers remain.
class MachineVerifier {
public:
  enum class Stage { SSA, PostRegAlloc };

  struct Result {
    std::vector<std::string> Errors;
    bool ok() const { return Errors.empty(); }
  };

  static Result verify(MFunction &F, Stage S);
};

} // namespace microisa

#endif

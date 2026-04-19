#ifndef MICROISA_CODEGEN_PASS_H
#define MICROISA_CODEGEN_PASS_H

#include <functional>
#include <memory>
#include <vector>

namespace microisa {

class MFunction;

/// A transform or analysis over one machine function. run() returns true when
/// it modifies the function.
class Pass {
public:
  virtual ~Pass() = default;
  virtual const char *name() const = 0;
  virtual bool run(MFunction &F) = 0;
};

/// Runs a fixed sequence of passes. An optional observer fires after each pass,
/// used by the driver to verify and/or dump intermediate machine IR.
class PassManager {
  std::vector<std::unique_ptr<Pass>> Passes;

public:
  std::function<void(const char *PassName, MFunction &)> AfterEachPass;

  Pass &add(std::unique_ptr<Pass> P) {
    Passes.push_back(std::move(P));
    return *Passes.back();
  }

  bool run(MFunction &F) {
    bool Changed = false;
    for (auto &P : Passes) {
      Changed |= P->run(F);
      if (AfterEachPass)
        AfterEachPass(P->name(), F);
    }
    return Changed;
  }
};

} // namespace microisa

#endif

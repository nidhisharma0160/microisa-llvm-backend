#ifndef MICROISA_CODEGEN_IRTRANSLATOR_H
#define MICROISA_CODEGEN_IRTRANSLATOR_H

#include <memory>
#include <string>

namespace llvm {
class Function;
}

namespace microisa {

class MFunction;

/// Lowers one LLVM IR function to generic (pre-selection) machine IR in SSA
/// form. Unsupported constructs (non-i32 arithmetic, vectors, indirect calls)
/// leave a non-empty error and abort the function.
class IRTranslator {
public:
  struct Result {
    std::unique_ptr<MFunction> Func;
    std::string Error;
    bool ok() const { return Error.empty(); }
  };

  static Result translate(const llvm::Function &F);
};

} // namespace microisa

#endif

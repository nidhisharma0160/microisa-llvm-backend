#ifndef MICROISA_CODEGEN_ASMPRINTER_H
#define MICROISA_CODEGEN_ASMPRINTER_H

#include <ostream>

namespace microisa {

class MFunction;

/// Emits MicroISA assembly for a fully-allocated machine function, including
/// the stack frame prologue/epilogue and lowering of copy/frame pseudos.
struct AsmPrinter {
  static void print(std::ostream &OS, MFunction &F);
};

} // namespace microisa

#endif

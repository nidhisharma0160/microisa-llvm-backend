#ifndef MICROISA_SUPPORT_MIRPRINTER_H
#define MICROISA_SUPPORT_MIRPRINTER_H

#include <ostream>

namespace microisa {

class MFunction;
class MBasicBlock;
class MInstr;
class MOperand;

/// Human-readable dump of machine IR, used by tests and by the driver's
/// -print-after-all option.
struct MIRPrinter {
  static void print(std::ostream &OS, const MFunction &F);
  static void print(std::ostream &OS, const MBasicBlock &B);
  static void printInstr(std::ostream &OS, const MInstr &I);
  static void printOperand(std::ostream &OS, const MOperand &O);
};

} // namespace microisa

#endif

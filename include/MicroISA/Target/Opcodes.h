#ifndef MICROISA_TARGET_OPCODES_H
#define MICROISA_TARGET_OPCODES_H

// Target opcode identifiers generated from MicroISAInstrInfo.td. The tablegen
// enum is the single source of truth for the instruction set; the descriptor
// below is the code-generator-facing view (mnemonic, format, scheduling).
#define GET_INSTRINFO_ENUM
#include "MicroISAGenInstrInfo.inc"

namespace microisa {

/// Assembly encoding family, driving operand formatting in the printer.
enum class InstrFormat { RType, IType, Load, Store, Branch, Jump, Nullary };

struct InstrDescriptor {
  const char *Mnemonic;
  InstrFormat Format;
  unsigned Latency;
  bool IsTerminator;
  bool IsBranch;
  bool IsCall;
  bool IsReturn;
  bool MayLoad;
  bool MayStore;
};

/// Lowest tablegen target-opcode value; generic opcodes stay well below it.
constexpr unsigned FirstTargetOpcode = 200;

inline bool isTargetOpcode(unsigned Opcode) { return Opcode >= FirstTargetOpcode; }
inline bool isGenericOpcode(unsigned Opcode) { return Opcode < FirstTargetOpcode; }

const InstrDescriptor &describe(unsigned TargetOpcode);

} // namespace microisa

#endif

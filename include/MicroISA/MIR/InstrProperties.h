#ifndef MICROISA_MIR_INSTRPROPERTIES_H
#define MICROISA_MIR_INSTRPROPERTIES_H

#include "MicroISA/MIR/Instruction.h"

namespace microisa {

// Uniform property queries over generic and target opcodes. Passes depend on
// these rather than on opcode ranges directly.
bool isTerminator(unsigned Opcode);
bool isBranch(unsigned Opcode);
bool isCall(unsigned Opcode);
bool isReturn(unsigned Opcode);
bool mayLoad(unsigned Opcode);
bool mayStore(unsigned Opcode);
bool hasSideEffects(unsigned Opcode);
unsigned latencyOf(unsigned Opcode);
const char *mnemonic(unsigned Opcode);

inline bool isTerminator(const MInstr &I) { return isTerminator(I.opcode()); }
inline bool isBranch(const MInstr &I) { return isBranch(I.opcode()); }
inline bool isCall(const MInstr &I) { return isCall(I.opcode()); }
inline bool isReturn(const MInstr &I) { return isReturn(I.opcode()); }
inline bool mayLoad(const MInstr &I) { return mayLoad(I.opcode()); }
inline bool mayStore(const MInstr &I) { return mayStore(I.opcode()); }
inline bool touchesMemory(const MInstr &I) {
  return mayLoad(I.opcode()) || mayStore(I.opcode());
}
inline bool hasSideEffects(const MInstr &I) { return hasSideEffects(I.opcode()); }

} // namespace microisa

#endif

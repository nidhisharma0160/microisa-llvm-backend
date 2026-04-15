#ifndef MICROISA_MIR_INSTRUCTION_H
#define MICROISA_MIR_INSTRUCTION_H

#include "MicroISA/MIR/Operand.h"

#include <vector>

namespace microisa {

class MBasicBlock;

/// One machine instruction: an opcode (generic or target) and an ordered
/// operand list with register defs written before uses, mirroring the LLVM
/// MachineInstr convention.
class MInstr {
  unsigned Opcode;
  std::vector<MOperand> Operands;
  MBasicBlock *Parent = nullptr;

public:
  explicit MInstr(unsigned Opcode) : Opcode(Opcode) {}

  unsigned opcode() const { return Opcode; }
  void setOpcode(unsigned Op) { Opcode = Op; }

  MBasicBlock *parent() const { return Parent; }
  void setParent(MBasicBlock *B) { Parent = B; }

  std::vector<MOperand> &operands() { return Operands; }
  const std::vector<MOperand> &operands() const { return Operands; }
  unsigned numOperands() const { return Operands.size(); }
  MOperand &operand(unsigned I) { return Operands[I]; }
  const MOperand &operand(unsigned I) const { return Operands[I]; }

  MInstr &addReg(Register R, bool IsDef, bool IsKill = false) {
    Operands.push_back(MOperand::createReg(R, IsDef, IsKill));
    return *this;
  }
  MInstr &addDef(Register R) { return addReg(R, /*IsDef=*/true); }
  MInstr &addUse(Register R) { return addReg(R, /*IsDef=*/false); }
  MInstr &addImm(int64_t V) {
    Operands.push_back(MOperand::createImm(V));
    return *this;
  }
  MInstr &addMBB(MBasicBlock *B) {
    Operands.push_back(MOperand::createMBB(B));
    return *this;
  }
  MInstr &addFrameIndex(int Index) {
    Operands.push_back(MOperand::createFrameIndex(Index));
    return *this;
  }
  MInstr &addSymbol(std::string Name) {
    Operands.push_back(MOperand::createSymbol(std::move(Name)));
    return *this;
  }

  Register definedReg() const {
    for (const MOperand &O : Operands)
      if (O.isDef())
        return O.reg();
    return NoRegister;
  }
  bool definesReg(Register R) const {
    for (const MOperand &O : Operands)
      if (O.isDef() && O.reg() == R)
        return true;
    return false;
  }
  bool readsReg(Register R) const {
    for (const MOperand &O : Operands)
      if (O.isUse() && O.reg() == R)
        return true;
    return false;
  }
};

} // namespace microisa

#endif

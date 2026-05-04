#ifndef MICROISA_MIR_OPERAND_H
#define MICROISA_MIR_OPERAND_H

#include "MicroISA/MIR/Register.h"

#include <cassert>
#include <cstdint>
#include <string>

namespace microisa {

class MBasicBlock;

/// A single instruction operand. Register operands carry def/use and kill
/// flags; the remaining kinds model immediates, block references, stack
/// slots, and external symbols.
class MOperand {
public:
  enum class Kind { Register, Immediate, BasicBlock, FrameIndex, Symbol };

private:
  Kind K;
  Register Reg;
  bool IsDef = false;
  bool IsKill = false;
  int64_t Imm = 0;
  MBasicBlock *MBB = nullptr;
  int FrameIndex = 0;
  std::string Sym;

  explicit MOperand(Kind K) : K(K) {}

public:
  static MOperand createReg(Register R, bool IsDef, bool IsKill = false) {
    MOperand O(Kind::Register);
    O.Reg = R;
    O.IsDef = IsDef;
    O.IsKill = IsKill;
    return O;
  }
  static MOperand createImm(int64_t V) {
    MOperand O(Kind::Immediate);
    O.Imm = V;
    return O;
  }
  static MOperand createMBB(MBasicBlock *B) {
    MOperand O(Kind::BasicBlock);
    O.MBB = B;
    return O;
  }
  static MOperand createFrameIndex(int Index) {
    MOperand O(Kind::FrameIndex);
    O.FrameIndex = Index;
    return O;
  }
  static MOperand createSymbol(std::string Name) {
    MOperand O(Kind::Symbol);
    O.Sym = std::move(Name);
    return O;
  }

  Kind kind() const { return K; }
  bool isReg() const { return K == Kind::Register; }
  bool isImm() const { return K == Kind::Immediate; }
  bool isMBB() const { return K == Kind::BasicBlock; }
  bool isFrameIndex() const { return K == Kind::FrameIndex; }
  bool isSymbol() const { return K == Kind::Symbol; }

  Register reg() const { assert(isReg()); return Reg; }
  void setReg(Register R) { assert(isReg()); Reg = R; }
  bool isDef() const { return isReg() && IsDef; }
  bool isUse() const { return isReg() && !IsDef; }
  bool isKill() const { return isReg() && IsKill; }
  void setIsKill(bool V = true) { assert(isReg()); IsKill = V; }
  void setIsDef(bool V = true) { assert(isReg()); IsDef = V; }

  int64_t imm() const { assert(isImm()); return Imm; }
  void setImm(int64_t V) { assert(isImm()); Imm = V; }

  MBasicBlock *mbb() const { assert(isMBB()); return MBB; }
  void setMBB(MBasicBlock *B) { assert(isMBB()); MBB = B; }
  int frameIndex() const { assert(isFrameIndex()); return FrameIndex; }
  const std::string &symbol() const { assert(isSymbol()); return Sym; }
};

} // namespace microisa

#endif

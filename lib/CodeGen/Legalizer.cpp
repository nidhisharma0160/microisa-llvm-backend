#include "MicroISA/CodeGen/Legalizer.h"

#include "MicroISA/MIR/Function.h"
#include "MicroISA/MIR/GenericOpcode.h"
#include "MicroISA/Target/Opcodes.h"
#include "MicroISA/Target/Registers.h"

namespace microisa {

namespace {

bool legalGeneric(unsigned Op) {
  switch (Op) {
  case COPY:
  case PHI:
  case IMPLICIT_DEF:
  case G_FRAME_INDEX:
  case G_GLOBAL_VALUE:
  case G_CONSTANT:
  case G_ADD:
  case G_SUB:
  case G_MUL:
  case G_AND:
  case G_OR:
  case G_XOR:
  case G_SHL:
  case G_LSHR:
  case G_ASHR:
  case G_ICMP:
  case G_LOAD:
  case G_STORE:
  case G_PTR_ADD:
  case G_BR:
  case G_BRCOND:
  case G_CALL:
  case G_RET:
    return true;
  default:
    return false;
  }
}

} // namespace

bool Legalizer::run(MFunction &F) {
  Error.clear();
  for (MBasicBlock &B : F.blocks())
    for (MInstr &I : B)
      if (isGenericOpcode(I.opcode()) && !legalGeneric(I.opcode())) {
        Error = "illegal generic opcode " + std::to_string(I.opcode());
        return false;
      }
  return false;
}

bool RegBankSelect::run(MFunction &F) {
  for (MBasicBlock &B : F.blocks())
    for (MInstr &I : B)
      for (const MOperand &O : I.operands())
        if (O.isReg() && O.reg().isVirtual())
          (void)F.regClassOf(O.reg()); // single GPR bank; nothing to reassign
  return false;
}

} // namespace microisa

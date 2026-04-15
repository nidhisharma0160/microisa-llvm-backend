#include "MicroISA/MIR/GenericOpcode.h"

namespace microisa {

const char *genericMnemonic(unsigned Opcode) {
  switch (Opcode) {
  case COPY:           return "COPY";
  case PHI:            return "PHI";
  case IMPLICIT_DEF:   return "IMPLICIT_DEF";
  case G_FRAME_INDEX:  return "G_FRAME_INDEX";
  case G_GLOBAL_VALUE: return "G_GLOBAL_VALUE";
  case G_CONSTANT:     return "G_CONSTANT";
  case G_ADD:          return "G_ADD";
  case G_SUB:          return "G_SUB";
  case G_MUL:          return "G_MUL";
  case G_AND:          return "G_AND";
  case G_OR:           return "G_OR";
  case G_XOR:          return "G_XOR";
  case G_SHL:          return "G_SHL";
  case G_LSHR:         return "G_LSHR";
  case G_ASHR:         return "G_ASHR";
  case G_ICMP:         return "G_ICMP";
  case G_LOAD:         return "G_LOAD";
  case G_STORE:        return "G_STORE";
  case G_PTR_ADD:      return "G_PTR_ADD";
  case G_TRUNC:        return "G_TRUNC";
  case G_ZEXT:         return "G_ZEXT";
  case G_SEXT:         return "G_SEXT";
  case G_BR:           return "G_BR";
  case G_BRCOND:       return "G_BRCOND";
  case G_CALL:         return "G_CALL";
  case G_RET:          return "G_RET";
  default:             return "<unknown-generic>";
  }
}

const char *condCodeName(CondCode CC) {
  switch (CC) {
  case CondCode::EQ:  return "eq";
  case CondCode::NE:  return "ne";
  case CondCode::SLT: return "slt";
  case CondCode::SLE: return "sle";
  case CondCode::SGT: return "sgt";
  case CondCode::SGE: return "sge";
  case CondCode::ULT: return "ult";
  case CondCode::ULE: return "ule";
  case CondCode::UGT: return "ugt";
  case CondCode::UGE: return "uge";
  }
  return "?";
}

CondCode invertCondCode(CondCode CC) {
  switch (CC) {
  case CondCode::EQ:  return CondCode::NE;
  case CondCode::NE:  return CondCode::EQ;
  case CondCode::SLT: return CondCode::SGE;
  case CondCode::SLE: return CondCode::SGT;
  case CondCode::SGT: return CondCode::SLE;
  case CondCode::SGE: return CondCode::SLT;
  case CondCode::ULT: return CondCode::UGE;
  case CondCode::ULE: return CondCode::UGT;
  case CondCode::UGT: return CondCode::ULE;
  case CondCode::UGE: return CondCode::ULT;
  }
  return CC;
}

} // namespace microisa

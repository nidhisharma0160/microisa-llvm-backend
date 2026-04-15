#include "MicroISA/MIR/InstrProperties.h"

#include "MicroISA/MIR/GenericOpcode.h"
#include "MicroISA/Target/Opcodes.h"

namespace microisa {

bool isTerminator(unsigned Opcode) {
  if (isTargetOpcode(Opcode))
    return describe(Opcode).IsTerminator;
  switch (Opcode) {
  case G_BR:
  case G_BRCOND:
  case G_RET:
    return true;
  default:
    return false;
  }
}

bool isBranch(unsigned Opcode) {
  if (isTargetOpcode(Opcode))
    return describe(Opcode).IsBranch;
  return Opcode == G_BR || Opcode == G_BRCOND;
}

bool isCall(unsigned Opcode) {
  if (isTargetOpcode(Opcode))
    return describe(Opcode).IsCall;
  return Opcode == G_CALL;
}

bool isReturn(unsigned Opcode) {
  if (isTargetOpcode(Opcode))
    return describe(Opcode).IsReturn;
  return Opcode == G_RET;
}

bool mayLoad(unsigned Opcode) {
  if (isTargetOpcode(Opcode))
    return describe(Opcode).MayLoad;
  return Opcode == G_LOAD;
}

bool mayStore(unsigned Opcode) {
  if (isTargetOpcode(Opcode))
    return describe(Opcode).MayStore;
  return Opcode == G_STORE;
}

bool hasSideEffects(unsigned Opcode) {
  return mayStore(Opcode) || isCall(Opcode) || isTerminator(Opcode);
}

unsigned latencyOf(unsigned Opcode) {
  if (isTargetOpcode(Opcode))
    return describe(Opcode).Latency;
  switch (Opcode) {
  case G_LOAD:
    return 3;
  case G_MUL:
    return 3;
  default:
    return 1;
  }
}

const char *mnemonic(unsigned Opcode) {
  if (isTargetOpcode(Opcode))
    return describe(Opcode).Mnemonic;
  return genericMnemonic(Opcode);
}

} // namespace microisa

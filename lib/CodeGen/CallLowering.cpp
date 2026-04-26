#include "MicroISA/CodeGen/CallLowering.h"

#include "MicroISA/Target/Registers.h"

namespace microisa {

std::vector<ArgLocation> lowerIntegerArguments(unsigned NumArgs) {
  const std::vector<unsigned> &ArgRegs = argumentGPRs();
  std::vector<ArgLocation> Locs;
  Locs.reserve(NumArgs);
  int StackOffset = 0;
  for (unsigned I = 0; I < NumArgs; ++I) {
    if (I < ArgRegs.size()) {
      Locs.push_back({true, ArgRegs[I], 0});
    } else {
      Locs.push_back({false, 0, StackOffset});
      StackOffset += 4;
    }
  }
  return Locs;
}

unsigned returnValueRegister() { return returnValueGPRs().front(); }

} // namespace microisa

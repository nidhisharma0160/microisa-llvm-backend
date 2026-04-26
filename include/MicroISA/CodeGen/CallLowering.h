#ifndef MICROISA_CODEGEN_CALLLOWERING_H
#define MICROISA_CODEGEN_CALLLOWERING_H

#include <vector>

namespace microisa {

/// Where one integer argument is passed under the MicroISA ABI.
struct ArgLocation {
  bool InRegister;
  unsigned PhysReg;   // valid when InRegister
  int StackOffset;    // byte offset into the outgoing area, otherwise
};

/// Assign N i32 arguments to r4..r7 then the stack, in declaration order.
std::vector<ArgLocation> lowerIntegerArguments(unsigned NumArgs);

/// Physical register holding an i32 return value.
unsigned returnValueRegister();

} // namespace microisa

#endif

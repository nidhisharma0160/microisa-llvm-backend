#ifndef MICROISA_TARGET_REGISTERS_H
#define MICROISA_TARGET_REGISTERS_H

#include <string>
#include <vector>

// Register and register-class identifiers generated from MicroISARegisters.td.
// Included at global scope; the generated file opens namespace llvm::MicroISA.
#define GET_REGINFO_ENUM
#include "MicroISAGenRegisterInfo.inc"

namespace microisa {

/// ABI register roles layered over the tablegen register file.
namespace abi {
constexpr unsigned Zero = llvm::MicroISA::R0;
constexpr unsigned StackPointer = llvm::MicroISA::R29;
constexpr unsigned FramePointer = llvm::MicroISA::R30;
constexpr unsigned ReturnAddress = llvm::MicroISA::R31;
} // namespace abi

constexpr unsigned NumGPRs = 32;

/// Physical GPR id for register index 0..31, robust to tablegen enum ordering.
unsigned gprPhysReg(unsigned Index);

/// Allocatable GPRs in preferred assignment order (caller-saved first).
const std::vector<unsigned> &gprAllocationOrder();
const std::vector<unsigned> &callerSavedGPRs();
const std::vector<unsigned> &calleeSavedGPRs();
const std::vector<unsigned> &argumentGPRs();
const std::vector<unsigned> &returnValueGPRs();

bool isReservedReg(unsigned PhysReg);
bool isAllocatableReg(unsigned PhysReg);
std::string registerName(unsigned PhysReg);

} // namespace microisa

#endif

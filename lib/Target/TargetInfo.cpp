#include "MicroISA/Target/Opcodes.h"
#include "MicroISA/Target/Registers.h"

#include <array>

namespace microisa {

namespace {

using llvm::MicroISA::R0;

// Register index 0..31 -> tablegen physical id, independent of enum ordering.
const std::array<unsigned, NumGPRs> &gprTable() {
  static const std::array<unsigned, NumGPRs> Table = {
      llvm::MicroISA::R0,  llvm::MicroISA::R1,  llvm::MicroISA::R2,
      llvm::MicroISA::R3,  llvm::MicroISA::R4,  llvm::MicroISA::R5,
      llvm::MicroISA::R6,  llvm::MicroISA::R7,  llvm::MicroISA::R8,
      llvm::MicroISA::R9,  llvm::MicroISA::R10, llvm::MicroISA::R11,
      llvm::MicroISA::R12, llvm::MicroISA::R13, llvm::MicroISA::R14,
      llvm::MicroISA::R15, llvm::MicroISA::R16, llvm::MicroISA::R17,
      llvm::MicroISA::R18, llvm::MicroISA::R19, llvm::MicroISA::R20,
      llvm::MicroISA::R21, llvm::MicroISA::R22, llvm::MicroISA::R23,
      llvm::MicroISA::R24, llvm::MicroISA::R25, llvm::MicroISA::R26,
      llvm::MicroISA::R27, llvm::MicroISA::R28, llvm::MicroISA::R29,
      llvm::MicroISA::R30, llvm::MicroISA::R31};
  return Table;
}

std::vector<unsigned> byIndices(std::initializer_list<unsigned> Indices) {
  std::vector<unsigned> Regs;
  Regs.reserve(Indices.size());
  for (unsigned I : Indices)
    Regs.push_back(gprTable()[I]);
  return Regs;
}

} // namespace

unsigned gprPhysReg(unsigned Index) { return gprTable()[Index]; }

bool isReservedReg(unsigned PhysReg) {
  return PhysReg == abi::Zero || PhysReg == abi::StackPointer ||
         PhysReg == abi::FramePointer || PhysReg == abi::ReturnAddress;
}

bool isAllocatableReg(unsigned PhysReg) {
  for (unsigned R : gprTable())
    if (R == PhysReg)
      return !isReservedReg(PhysReg);
  return false;
}

const std::vector<unsigned> &gprAllocationOrder() {
  static const std::vector<unsigned> Order = byIndices(
      {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 26, 27, 28,
       16, 17, 18, 19, 20, 21, 22, 23});
  return Order;
}

const std::vector<unsigned> &callerSavedGPRs() {
  static const std::vector<unsigned> Regs = byIndices(
      {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 26, 27, 28});
  return Regs;
}

const std::vector<unsigned> &calleeSavedGPRs() {
  static const std::vector<unsigned> Regs =
      byIndices({16, 17, 18, 19, 20, 21, 22, 23});
  return Regs;
}

const std::vector<unsigned> &argumentGPRs() {
  static const std::vector<unsigned> Regs = byIndices({4, 5, 6, 7});
  return Regs;
}

const std::vector<unsigned> &returnValueGPRs() {
  static const std::vector<unsigned> Regs = byIndices({4, 5});
  return Regs;
}

std::string registerName(unsigned PhysReg) {
  if (PhysReg == abi::Zero)
    return "zero";
  if (PhysReg == abi::StackPointer)
    return "sp";
  if (PhysReg == abi::FramePointer)
    return "fp";
  if (PhysReg == abi::ReturnAddress)
    return "lr";
  const auto &Table = gprTable();
  for (unsigned I = 0; I < NumGPRs; ++I)
    if (Table[I] == PhysReg)
      return "r" + std::to_string(I);
  if (PhysReg == llvm::MicroISA::LANEID)
    return "laneid";
  if (PhysReg == llvm::MicroISA::WARPID)
    return "warpid";
  if (PhysReg == llvm::MicroISA::NLANES)
    return "nlanes";
  return "noreg";
}

const InstrDescriptor &describe(unsigned TargetOpcode) {
  using llvm::MicroISA::ADD;
  namespace T = llvm::MicroISA;
  static const InstrDescriptor Unknown{
      "<unknown>", InstrFormat::Nullary, 1, false, false, false, false, false,
      false};

#define DESC(Mn, Fmt, Lat, Term, Br, Call, Ret, Ld, St)                        \
  { Mn, InstrFormat::Fmt, Lat, Term, Br, Call, Ret, Ld, St }

  switch (TargetOpcode) {
  case T::ADD:  { static const InstrDescriptor D = DESC("add",  RType, 1, false, false, false, false, false, false); return D; }
  case T::SUB:  { static const InstrDescriptor D = DESC("sub",  RType, 1, false, false, false, false, false, false); return D; }
  case T::MUL:  { static const InstrDescriptor D = DESC("mul",  RType, 3, false, false, false, false, false, false); return D; }
  case T::AND:  { static const InstrDescriptor D = DESC("and",  RType, 1, false, false, false, false, false, false); return D; }
  case T::OR:   { static const InstrDescriptor D = DESC("or",   RType, 1, false, false, false, false, false, false); return D; }
  case T::XOR:  { static const InstrDescriptor D = DESC("xor",  RType, 1, false, false, false, false, false, false); return D; }
  case T::SLL:  { static const InstrDescriptor D = DESC("sll",  RType, 1, false, false, false, false, false, false); return D; }
  case T::SRL:  { static const InstrDescriptor D = DESC("srl",  RType, 1, false, false, false, false, false, false); return D; }
  case T::SRA:  { static const InstrDescriptor D = DESC("sra",  RType, 1, false, false, false, false, false, false); return D; }
  case T::SLT:  { static const InstrDescriptor D = DESC("slt",  RType, 1, false, false, false, false, false, false); return D; }
  case T::ADDI: { static const InstrDescriptor D = DESC("addi", IType, 1, false, false, false, false, false, false); return D; }
  case T::ANDI: { static const InstrDescriptor D = DESC("andi", IType, 1, false, false, false, false, false, false); return D; }
  case T::ORI:  { static const InstrDescriptor D = DESC("ori",  IType, 1, false, false, false, false, false, false); return D; }
  case T::XORI: { static const InstrDescriptor D = DESC("xori", IType, 1, false, false, false, false, false, false); return D; }
  case T::SLLI: { static const InstrDescriptor D = DESC("slli", IType, 1, false, false, false, false, false, false); return D; }
  case T::SRLI: { static const InstrDescriptor D = DESC("srli", IType, 1, false, false, false, false, false, false); return D; }
  case T::LUI:  { static const InstrDescriptor D = DESC("lui",  IType, 1, false, false, false, false, false, false); return D; }
  case T::LW:   { static const InstrDescriptor D = DESC("lw",   Load,  3, false, false, false, false, true,  false); return D; }
  case T::SW:   { static const InstrDescriptor D = DESC("sw",   Store, 1, false, false, false, false, false, true);  return D; }
  case T::BEQ:  { static const InstrDescriptor D = DESC("beq",  Branch, 1, true, true, false, false, false, false); return D; }
  case T::BNE:  { static const InstrDescriptor D = DESC("bne",  Branch, 1, true, true, false, false, false, false); return D; }
  case T::BLT:  { static const InstrDescriptor D = DESC("blt",  Branch, 1, true, true, false, false, false, false); return D; }
  case T::JMP:  { static const InstrDescriptor D = DESC("jmp",  Jump, 1, true, false, false, false, false, false); return D; }
  case T::CALL: { static const InstrDescriptor D = DESC("call", Jump, 1, false, false, true, false, false, false); return D; }
  case T::RET:  { static const InstrDescriptor D = DESC("ret",  Nullary, 1, true, false, false, true, false, false); return D; }
  default:      return Unknown;
  }
#undef DESC
}

} // namespace microisa

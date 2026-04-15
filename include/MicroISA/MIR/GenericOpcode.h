#ifndef MICROISA_MIR_GENERICOPCODE_H
#define MICROISA_MIR_GENERICOPCODE_H

namespace microisa {

/// Target-independent opcodes produced before instruction selection, plus the
/// two structural opcodes (COPY, PHI) that survive into selected code.
enum GenericOpcode : unsigned {
  G_INVALID = 0,

  COPY,
  PHI,
  IMPLICIT_DEF,
  G_FRAME_INDEX,
  G_GLOBAL_VALUE,

  G_CONSTANT,

  G_ADD,
  G_SUB,
  G_MUL,
  G_AND,
  G_OR,
  G_XOR,
  G_SHL,
  G_LSHR,
  G_ASHR,

  G_ICMP,

  G_LOAD,
  G_STORE,
  G_PTR_ADD,

  G_TRUNC,
  G_ZEXT,
  G_SEXT,

  G_BR,
  G_BRCOND,
  G_CALL,
  G_RET,

  G_LAST
};

/// Integer comparison predicates carried as an immediate operand of G_ICMP and
/// consumed by branch selection.
enum class CondCode : unsigned {
  EQ, NE, SLT, SLE, SGT, SGE, ULT, ULE, UGT, UGE
};

const char *genericMnemonic(unsigned Opcode);
const char *condCodeName(CondCode CC);
CondCode invertCondCode(CondCode CC);

} // namespace microisa

#endif

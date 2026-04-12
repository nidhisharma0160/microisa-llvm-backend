//===-- MicroISAInstrFormats.td - Encoding formats -------*- tablegen -*-===//
// Fixed 32-bit encodings: 6-bit primary opcode with R/I/branch layouts.
//===----------------------------------------------------------------------===//

def uimm16 : Operand<i32>;
def simm16 : Operand<i32> { let DecoderMethod = "decodeSImm16"; }
def brtarget : Operand<OtherVT> { let OperandType = "OPERAND_PCREL"; }
def calltarget : Operand<i32>;

class MicroISAInst<dag outs, dag ins, string asmstr, list<dag> pattern>
    : Instruction {
  field bits<32> Inst;
  let Namespace = "MicroISA";
  let Size = 4;
  let OutOperandList = outs;
  let InOperandList = ins;
  let AsmString = asmstr;
  let Pattern = pattern;

  bits<6> Opcode;
  let Inst{31-26} = Opcode;
}

// rd <- rs1 op rs2
class RType<bits<6> op, dag outs, dag ins, string asmstr>
    : MicroISAInst<outs, ins, asmstr, []> {
  bits<5> rd;
  bits<5> rs1;
  bits<5> rs2;
  let Opcode = op;
  let Inst{25-21} = rd;
  let Inst{20-16} = rs1;
  let Inst{15-11} = rs2;
  let Inst{10-0} = 0;
}

// rd <- rs1 op imm16
class IType<bits<6> op, dag outs, dag ins, string asmstr>
    : MicroISAInst<outs, ins, asmstr, []> {
  bits<5> rd;
  bits<5> rs1;
  bits<16> imm;
  let Opcode = op;
  let Inst{25-21} = rd;
  let Inst{20-16} = rs1;
  let Inst{15-0} = imm;
}

// branch rs1, rs2, imm16
class BType<bits<6> op, dag outs, dag ins, string asmstr>
    : MicroISAInst<outs, ins, asmstr, []> {
  bits<5> rs1;
  bits<5> rs2;
  bits<16> imm;
  let Opcode = op;
  let Inst{25-21} = rs1;
  let Inst{20-16} = rs2;
  let Inst{15-0} = imm;
  let isBranch = 1;
  let isTerminator = 1;
}

// jump/call imm26
class JType<bits<6> op, dag outs, dag ins, string asmstr>
    : MicroISAInst<outs, ins, asmstr, []> {
  bits<26> target;
  let Opcode = op;
  let Inst{25-0} = target;
}

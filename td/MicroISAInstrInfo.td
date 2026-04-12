//===-- MicroISAInstrInfo.td - Instruction set -----------*- tablegen -*-===//

// Register-register arithmetic and logic.
def ADD  : RType<0x01, (outs GPR:$rd), (ins GPR:$rs1, GPR:$rs2), "add $rd, $rs1, $rs2">;
def SUB  : RType<0x02, (outs GPR:$rd), (ins GPR:$rs1, GPR:$rs2), "sub $rd, $rs1, $rs2">;
def MUL  : RType<0x03, (outs GPR:$rd), (ins GPR:$rs1, GPR:$rs2), "mul $rd, $rs1, $rs2">;
def AND  : RType<0x04, (outs GPR:$rd), (ins GPR:$rs1, GPR:$rs2), "and $rd, $rs1, $rs2">;
def OR   : RType<0x05, (outs GPR:$rd), (ins GPR:$rs1, GPR:$rs2), "or $rd, $rs1, $rs2">;
def XOR  : RType<0x06, (outs GPR:$rd), (ins GPR:$rs1, GPR:$rs2), "xor $rd, $rs1, $rs2">;
def SLL  : RType<0x07, (outs GPR:$rd), (ins GPR:$rs1, GPR:$rs2), "sll $rd, $rs1, $rs2">;
def SRL  : RType<0x08, (outs GPR:$rd), (ins GPR:$rs1, GPR:$rs2), "srl $rd, $rs1, $rs2">;
def SRA  : RType<0x09, (outs GPR:$rd), (ins GPR:$rs1, GPR:$rs2), "sra $rd, $rs1, $rs2">;
def SLT  : RType<0x0a, (outs GPR:$rd), (ins GPR:$rs1, GPR:$rs2), "slt $rd, $rs1, $rs2">;

// Register-immediate arithmetic and logic.
def ADDI : IType<0x11, (outs GPR:$rd), (ins GPR:$rs1, simm16:$imm), "addi $rd, $rs1, $imm">;
def ANDI : IType<0x12, (outs GPR:$rd), (ins GPR:$rs1, uimm16:$imm), "andi $rd, $rs1, $imm">;
def ORI  : IType<0x13, (outs GPR:$rd), (ins GPR:$rs1, uimm16:$imm), "ori $rd, $rs1, $imm">;
def XORI : IType<0x14, (outs GPR:$rd), (ins GPR:$rs1, uimm16:$imm), "xori $rd, $rs1, $imm">;
def SLLI : IType<0x15, (outs GPR:$rd), (ins GPR:$rs1, uimm16:$imm), "slli $rd, $rs1, $imm">;
def SRLI : IType<0x16, (outs GPR:$rd), (ins GPR:$rs1, uimm16:$imm), "srli $rd, $rs1, $imm">;

// Load upper immediate: rd <- imm << 16.
def LUI  : IType<0x17, (outs GPR:$rd), (ins uimm16:$imm), "lui $rd, $imm"> {
  let rs1 = 0;
}

// Memory: word load/store with base+displacement.
let mayLoad = 1 in
def LW   : IType<0x20, (outs GPR:$rd), (ins GPR:$rs1, simm16:$imm), "lw $rd, $imm($rs1)">;

let mayStore = 1 in
def SW   : IType<0x21, (outs), (ins GPR:$rd, GPR:$rs1, simm16:$imm), "sw $rd, $imm($rs1)">;

// Conditional branches.
def BEQ  : BType<0x30, (outs), (ins GPR:$rs1, GPR:$rs2, brtarget:$imm), "beq $rs1, $rs2, $imm">;
def BNE  : BType<0x31, (outs), (ins GPR:$rs1, GPR:$rs2, brtarget:$imm), "bne $rs1, $rs2, $imm">;
def BLT  : BType<0x32, (outs), (ins GPR:$rs1, GPR:$rs2, brtarget:$imm), "blt $rs1, $rs2, $imm">;

// Unconditional control flow.
let isBarrier = 1, isTerminator = 1 in
def JMP  : JType<0x38, (outs), (ins brtarget:$target), "jmp $target">;

let isCall = 1 in
def CALL : JType<0x39, (outs), (ins calltarget:$target), "call $target">;

let isReturn = 1, isTerminator = 1, isBarrier = 1 in
def RET  : MicroISAInst<(outs), (ins), "ret", []> {
  let Opcode = 0x3f;
  let Inst{25-0} = 0;
}

//===-- MicroISACallingConv.td - Calling convention ------*- tablegen -*-===//
// Integer ABI: first four scalar arguments in r4-r7, remainder on the stack;
// results in r4-r5; r16-r23 are callee-saved.
//===----------------------------------------------------------------------===//

def CC_MicroISA : CallingConv<[
  CCIfType<[i1, i8, i16], CCPromoteToType<i32>>,
  CCIfType<[i32], CCAssignToReg<[R4, R5, R6, R7]>>,
  CCIfType<[i32], CCAssignToStack<4, 4>>
]>;

def RetCC_MicroISA : CallingConv<[
  CCIfType<[i1, i8, i16], CCPromoteToType<i32>>,
  CCIfType<[i32], CCAssignToReg<[R4, R5]>>
]>;

def CSR_MicroISA : CalleeSavedRegs<(add R16, R17, R18, R19, R20, R21, R22, R23)>;

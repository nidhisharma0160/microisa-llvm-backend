//===-- MicroISA.td - Target description root -------------*- tablegen -*-===//
// Aggregates the MicroISA target description consumed by llvm-tblgen.
//===----------------------------------------------------------------------===//

include "llvm/Target/Target.td"

include "MicroISARegisters.td"
include "MicroISACallingConv.td"
include "MicroISAInstrFormats.td"
include "MicroISAInstrInfo.td"

def MicroISAInstrInfo : InstrInfo;

def MicroISA : Target {
  let InstructionSet = MicroISAInstrInfo;
}

def : Processor<"generic", NoItineraries, []>;

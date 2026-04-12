//===-- MicroISARegisters.td - Register file -------------*- tablegen -*-===//
// 32 general-purpose registers plus read-only SIMT special registers.
//===----------------------------------------------------------------------===//

class MicroISAReg<bits<16> enc, string n> : Register<n> {
  let HWEncoding = enc;
  let Namespace = "MicroISA";
}

foreach i = 0-31 in {
  def R#i : MicroISAReg<i, "r"#i>;
}

// Read-only special registers exposing the SIMT execution grid to a lane.
def LANEID : MicroISAReg<32, "laneid">;
def WARPID : MicroISAReg<33, "warpid">;
def NLANES : MicroISAReg<34, "nlanes">;

// Allocatable integer register class.
def GPR : RegisterClass<"MicroISA", [i32], 32, (sequence "R%u", 0, 31)>;

// Non-allocatable special register class (read-only sources).
def SREG : RegisterClass<"MicroISA", [i32], 32, (add LANEID, WARPID, NLANES)> {
  let isAllocatable = 0;
}

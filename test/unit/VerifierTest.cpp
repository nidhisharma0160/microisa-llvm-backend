#include "TestFramework.h"

#include "MicroISA/CodeGen/MachineVerifier.h"
#include "MicroISA/MIR/Function.h"
#include "MicroISA/MIR/GenericOpcode.h"

using namespace microisa;

MICROISA_TEST(VerifierAcceptsValidSSA) {
  MFunction F("ok");
  Register V0 = F.createVirtualRegister(0);
  Register V1 = F.createVirtualRegister(0);
  auto *E = F.createBlock("e");
  E->append(MInstr(G_CONSTANT).addDef(V0).addImm(3));
  E->append(MInstr(G_ADD).addDef(V1).addUse(V0).addUse(V0));
  E->append(MInstr(G_RET).addUse(V1));

  auto R = MachineVerifier::verify(F, MachineVerifier::Stage::SSA);
  REQUIRE(R.ok());
}

MICROISA_TEST(VerifierDetectsMultipleDefs) {
  MFunction F("dup");
  Register V0 = F.createVirtualRegister(0);
  auto *E = F.createBlock("e");
  E->append(MInstr(G_CONSTANT).addDef(V0).addImm(1));
  E->append(MInstr(G_CONSTANT).addDef(V0).addImm(2));
  E->append(MInstr(G_RET).addUse(V0));

  auto R = MachineVerifier::verify(F, MachineVerifier::Stage::SSA);
  REQUIRE(!R.ok());
}

MICROISA_TEST(VerifierDetectsUseBeforeDef) {
  MFunction F("ubd");
  Register V0 = F.createVirtualRegister(0);
  Register V1 = F.createVirtualRegister(0);
  auto *E = F.createBlock("e");
  E->append(MInstr(G_ADD).addDef(V1).addUse(V0).addUse(V0));
  E->append(MInstr(G_CONSTANT).addDef(V0).addImm(1));
  E->append(MInstr(G_RET).addUse(V1));

  auto R = MachineVerifier::verify(F, MachineVerifier::Stage::SSA);
  REQUIRE(!R.ok());
}

MICROISA_TEST(VerifierDetectsSurvivingVReg) {
  MFunction F("vreg");
  Register V0 = F.createVirtualRegister(0);
  auto *E = F.createBlock("e");
  E->append(MInstr(G_CONSTANT).addDef(V0).addImm(1));
  E->append(MInstr(G_RET).addUse(V0));

  auto R = MachineVerifier::verify(F, MachineVerifier::Stage::PostRegAlloc);
  REQUIRE(!R.ok());
}

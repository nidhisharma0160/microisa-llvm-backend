#include "TestFramework.h"

#include "MicroISA/Analysis/Liveness.h"
#include "MicroISA/MIR/Function.h"
#include "MicroISA/MIR/GenericOpcode.h"

using namespace microisa;

MICROISA_TEST(LivenessStraightLine) {
  MFunction F("sl");
  Register V0 = F.createVirtualRegister(0);
  Register V1 = F.createVirtualRegister(0);
  auto *E = F.createBlock("e");
  auto *N = F.createBlock("n");
  E->addSuccessor(N);
  E->append(MInstr(G_CONSTANT).addDef(V0).addImm(7));
  E->append(MInstr(G_BR).addMBB(N));
  N->append(MInstr(G_ADD).addDef(V1).addUse(V0).addUse(V0));
  N->append(MInstr(G_RET).addUse(V1));

  Liveness L;
  L.compute(F);

  REQUIRE(L.isLiveOut(E, V0));
  REQUIRE(L.isLiveIn(N, V0));
  REQUIRE(!L.isLiveIn(E, V0));
  REQUIRE(!L.isLiveOut(N, V0));
  REQUIRE(!L.isLiveOut(N, V1));
}

MICROISA_TEST(LivenessLoopWithPhi) {
  MFunction F("loop");
  Register V0 = F.createVirtualRegister(0);
  Register V1 = F.createVirtualRegister(0);
  Register V2 = F.createVirtualRegister(0);
  auto *E = F.createBlock("e");
  auto *H = F.createBlock("h");
  auto *X = F.createBlock("x");
  E->addSuccessor(H);
  H->addSuccessor(H);
  H->addSuccessor(X);

  E->append(MInstr(G_CONSTANT).addDef(V0).addImm(1));
  E->append(MInstr(G_BR).addMBB(H));

  MInstr Phi(PHI);
  Phi.addDef(V1).addUse(V0).addMBB(E).addUse(V2).addMBB(H);
  H->append(std::move(Phi));
  H->append(MInstr(G_ADD).addDef(V2).addUse(V1).addUse(V0));
  H->append(MInstr(G_BRCOND).addUse(V2).addMBB(H));
  H->append(MInstr(G_BR).addMBB(X));

  X->append(MInstr(G_RET).addUse(V1));

  Liveness L;
  L.compute(F);

  REQUIRE(L.isLiveIn(H, V0));
  REQUIRE(L.isLiveOut(H, V0));  // needed across the back-edge
  REQUIRE(L.isLiveOut(H, V2));  // consumed by the PHI back-edge input
  REQUIRE(L.isLiveOut(H, V1));  // flows out to X
  REQUIRE(L.isLiveIn(X, V1));
  REQUIRE(!L.isLiveIn(H, V1));  // defined by the PHI in H
}

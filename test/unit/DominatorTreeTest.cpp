#include "TestFramework.h"

#include "MicroISA/Analysis/DominatorTree.h"
#include "MicroISA/MIR/Function.h"

using namespace microisa;

MICROISA_TEST(DomDiamond) {
  MFunction F("diamond");
  auto *E = F.createBlock("entry");
  auto *A = F.createBlock("a");
  auto *B = F.createBlock("b");
  auto *C = F.createBlock("c");
  E->addSuccessor(A);
  E->addSuccessor(B);
  A->addSuccessor(C);
  B->addSuccessor(C);

  DominatorTree DT;
  DT.compute(F);

  REQUIRE(DT.dominates(E, A));
  REQUIRE(DT.dominates(E, C));
  REQUIRE(!DT.dominates(A, C));
  REQUIRE(!DT.dominates(B, C));
  REQUIRE_EQ(DT.immediateDominator(C), E);
  REQUIRE_EQ(DT.immediateDominator(A), E);
}

MICROISA_TEST(DomLoopBackEdge) {
  MFunction F("loop");
  auto *E = F.createBlock("e");
  auto *H = F.createBlock("h");
  auto *X = F.createBlock("x");
  E->addSuccessor(H);
  H->addSuccessor(H);
  H->addSuccessor(X);

  DominatorTree DT;
  DT.compute(F);

  REQUIRE(DT.dominates(E, H));
  REQUIRE(DT.dominates(H, X));
  REQUIRE(DT.dominates(E, X));
  REQUIRE(!DT.dominates(X, H));
  REQUIRE_EQ(DT.immediateDominator(H), E);
  REQUIRE_EQ(DT.immediateDominator(X), H);
}

MICROISA_TEST(DomSingleBlock) {
  MFunction F("single");
  auto *E = F.createBlock("e");
  DominatorTree DT;
  DT.compute(F);
  REQUIRE(DT.dominates(E, E));
  REQUIRE_EQ(DT.immediateDominator(E), E);
}

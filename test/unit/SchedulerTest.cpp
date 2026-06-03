#include "TestFramework.h"

#include "MicroISA/CodeGen/ListScheduler.h"
#include "MicroISA/MIR/Function.h"
#include "MicroISA/Target/Opcodes.h"
#include "MicroISA/Target/Registers.h"

using namespace microisa;
namespace T = llvm::MicroISA;

static Register phys(unsigned I) { return Register::physical(gprPhysReg(I)); }

MICROISA_TEST(SchedulerHidesLoadLatency) {
  MFunction F("sched");
  auto *B = F.createBlock("b");
  B->append(MInstr(T::LW).addDef(phys(1)).addUse(phys(2)).addImm(0));
  B->append(MInstr(T::ADD).addDef(phys(3)).addUse(phys(1)).addUse(phys(4)));
  B->append(MInstr(T::ADD).addDef(phys(5)).addUse(phys(6)).addUse(phys(7)));
  B->append(MInstr(T::ADD).addDef(phys(8)).addUse(phys(9)).addUse(phys(10)));

  unsigned Before = ListScheduler::modeledCycles(*B);
  ListScheduler().run(F);
  unsigned After = ListScheduler::modeledCycles(*B);
  REQUIRE(After < Before);

  int LoadPos = -1, UsePos = -1, Idx = 0;
  for (const MInstr &I : *B) {
    if (I.opcode() == T::LW)
      LoadPos = Idx;
    if (I.opcode() == T::ADD && I.readsReg(phys(1)))
      UsePos = Idx;
    ++Idx;
  }
  REQUIRE(LoadPos >= 0);
  REQUIRE(UsePos > LoadPos); // consumer stays after the load
}

MICROISA_TEST(SchedulerPreservesMemoryOrder) {
  MFunction F("mem");
  auto *B = F.createBlock("b");
  B->append(MInstr(T::SW).addUse(phys(1)).addUse(phys(2)).addImm(0));
  B->append(MInstr(T::SW).addUse(phys(3)).addUse(phys(4)).addImm(4));

  ListScheduler().run(F);
  auto It = B->begin();
  REQUIRE(It->opcode() == T::SW);
  REQUIRE(It->operands()[0].reg() == phys(1)); // first store stays first
}

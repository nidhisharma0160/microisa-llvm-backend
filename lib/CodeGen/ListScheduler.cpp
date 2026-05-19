#include "MicroISA/CodeGen/ListScheduler.h"

#include "MicroISA/MIR/Function.h"
#include "MicroISA/MIR/InstrProperties.h"

#include <algorithm>
#include <unordered_map>
#include <vector>

namespace microisa {

namespace {

void regsOf(const MInstr &I, std::vector<Register> &Defs,
            std::vector<Register> &Uses) {
  for (const MOperand &O : I.operands())
    if (O.isReg() && O.reg().isValid())
      (O.isDef() ? Defs : Uses).push_back(O.reg());
}

bool overlaps(const std::vector<Register> &A, const std::vector<Register> &B) {
  for (Register X : A)
    for (Register Y : B)
      if (X == Y)
        return true;
  return false;
}

// True if J (later in program order) must stay after I.
bool dependent(const MInstr &I, const MInstr &J) {
  std::vector<Register> DI, UI, DJ, UJ;
  regsOf(I, DI, UI);
  regsOf(J, DJ, UJ);
  if (overlaps(DI, UJ) || overlaps(UI, DJ) || overlaps(DI, DJ))
    return true; // RAW, WAR, WAW
  if (touchesMemory(I) && touchesMemory(J) && (mayStore(I) || mayStore(J)))
    return true; // conservative memory ordering
  return false;
}

std::vector<size_t> scheduleRegion(const std::vector<MInstr> &R) {
  size_t N = R.size();
  std::vector<std::vector<size_t>> Succ(N);
  std::vector<unsigned> Indeg(N, 0), Latency(N), Height(N);
  for (size_t I = 0; I < N; ++I)
    Latency[I] = latencyOf(R[I].opcode());

  for (size_t I = 0; I < N; ++I)
    for (size_t J = I + 1; J < N; ++J)
      if (dependent(R[I], R[J])) {
        Succ[I].push_back(J);
        ++Indeg[J];
      }

  // Edges only go forward, so descending index is a reverse-topological walk.
  for (size_t I = N; I-- > 0;) {
    Height[I] = Latency[I];
    for (size_t S : Succ[I])
      Height[I] = std::max(Height[I], Latency[I] + Height[S]);
  }

  // Cycle-aware list scheduling: among the operand-ready instructions at the
  // current cycle, issue the one on the longest critical path; if all ready
  // instructions still await a producer's latency, advance to when one frees.
  std::vector<size_t> Order;
  std::vector<char> Done(N, 0);
  std::vector<unsigned> Deg = Indeg, Avail(N, 0), Finish(N, 0);
  unsigned Cycle = 0;
  for (size_t Count = 0; Count < N;) {
    long Best = -1;
    for (size_t I = 0; I < N; ++I)
      if (!Done[I] && Deg[I] == 0 && Avail[I] <= Cycle &&
          (Best < 0 || Height[I] > Height[Best]))
        Best = static_cast<long>(I);
    if (Best < 0) {
      unsigned Next = ~0u;
      for (size_t I = 0; I < N; ++I)
        if (!Done[I] && Deg[I] == 0)
          Next = std::min(Next, Avail[I]);
      Cycle = Next;
      continue;
    }
    Done[Best] = 1;
    Order.push_back(Best);
    unsigned Start = std::max(Cycle, Avail[Best]);
    Finish[Best] = Start + Latency[Best];
    Cycle = Start + 1;
    for (size_t S : Succ[Best]) {
      Avail[S] = std::max(Avail[S], Finish[Best]);
      --Deg[S];
    }
    ++Count;
  }
  return Order;
}

} // namespace

unsigned ListScheduler::modeledCycles(const MBasicBlock &B) {
  std::unordered_map<Register, unsigned> Ready;
  unsigned Cycle = 0;
  for (const MInstr &I : B) {
    std::vector<Register> Defs, Uses;
    regsOf(I, Defs, Uses);
    unsigned Start = Cycle;
    for (Register U : Uses) {
      auto It = Ready.find(U);
      if (It != Ready.end())
        Start = std::max(Start, It->second);
    }
    Cycle = Start + 1;
    unsigned Lat = latencyOf(I.opcode());
    for (Register D : Defs)
      Ready[D] = Start + Lat;
  }
  return Cycle;
}

bool ListScheduler::run(MFunction &F) {
  bool Changed = false;
  for (MBasicBlock &B : F.blocks()) {
    std::vector<MInstr> Old;
    for (MInstr &I : B)
      Old.push_back(std::move(I));
    B.instructions().clear();

    std::vector<MInstr> Region;
    auto flush = [&]() {
      if (Region.empty())
        return;
      std::vector<size_t> Order = scheduleRegion(Region);
      for (size_t K = 0; K < Order.size(); ++K) {
        if (Order[K] != K)
          Changed = true;
        B.append(std::move(Region[Order[K]]));
      }
      Region.clear();
    };

    for (MInstr &I : Old) {
      if (isCall(I) || isTerminator(I)) {
        flush();
        B.append(std::move(I));
      } else {
        Region.push_back(std::move(I));
      }
    }
    flush();
  }
  return Changed;
}

} // namespace microisa

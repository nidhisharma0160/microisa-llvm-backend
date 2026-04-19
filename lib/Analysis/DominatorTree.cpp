#include "MicroISA/Analysis/DominatorTree.h"

#include "MicroISA/MIR/BasicBlock.h"
#include "MicroISA/MIR/Function.h"

#include <vector>

namespace microisa {

namespace {

// Iterative postorder DFS from the entry block over CFG successors.
void computePostorder(const MBasicBlock *Entry,
                      std::vector<const MBasicBlock *> &Postorder,
                      std::unordered_map<const MBasicBlock *, unsigned> &Num) {
  std::vector<std::pair<const MBasicBlock *, size_t>> Stack;
  std::unordered_map<const MBasicBlock *, bool> Visited;
  Stack.push_back({Entry, 0});
  Visited[Entry] = true;
  while (!Stack.empty()) {
    auto &[B, Index] = Stack.back();
    const auto &Succs = B->successors();
    if (Index < Succs.size()) {
      const MBasicBlock *S = Succs[Index++];
      if (!Visited[S]) {
        Visited[S] = true;
        Stack.push_back({S, 0});
      }
    } else {
      Num[B] = Postorder.size();
      Postorder.push_back(B);
      Stack.pop_back();
    }
  }
}

} // namespace

void DominatorTree::compute(MFunction &F) {
  IDom.clear();
  PostorderNum.clear();
  Entry = F.entry();
  if (!Entry)
    return;

  std::vector<const MBasicBlock *> Postorder;
  computePostorder(Entry, Postorder, PostorderNum);

  // Reverse postorder gives a topological-ish order for the forward dataflow.
  std::vector<const MBasicBlock *> RPO(Postorder.rbegin(), Postorder.rend());
  IDom[Entry] = Entry;

  auto intersect = [&](const MBasicBlock *A,
                       const MBasicBlock *B) -> const MBasicBlock * {
    while (A != B) {
      while (PostorderNum[A] < PostorderNum[B])
        A = IDom[A];
      while (PostorderNum[B] < PostorderNum[A])
        B = IDom[B];
    }
    return A;
  };

  bool Changed = true;
  while (Changed) {
    Changed = false;
    for (const MBasicBlock *B : RPO) {
      if (B == Entry)
        continue;
      const MBasicBlock *NewIDom = nullptr;
      for (const MBasicBlock *P : B->predecessors()) {
        if (!IDom.count(P))
          continue; // predecessor not yet processed / unreachable
        NewIDom = NewIDom ? intersect(P, NewIDom) : P;
      }
      if (NewIDom && IDom[B] != NewIDom) {
        IDom[B] = NewIDom;
        Changed = true;
      }
    }
  }
}

const MBasicBlock *
DominatorTree::immediateDominator(const MBasicBlock *B) const {
  auto It = IDom.find(B);
  return It == IDom.end() ? nullptr : It->second;
}

bool DominatorTree::dominates(const MBasicBlock *A, const MBasicBlock *B) const {
  if (A == B)
    return true;
  if (!isReachable(A) || !isReachable(B))
    return false;
  const MBasicBlock *Cur = B;
  while (Cur != Entry) {
    Cur = IDom.at(Cur);
    if (Cur == A)
      return true;
  }
  return A == Entry;
}

} // namespace microisa

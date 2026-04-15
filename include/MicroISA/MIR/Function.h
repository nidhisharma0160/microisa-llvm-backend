#ifndef MICROISA_MIR_FUNCTION_H
#define MICROISA_MIR_FUNCTION_H

#include "MicroISA/MIR/BasicBlock.h"
#include "MicroISA/MIR/Register.h"

#include <cassert>
#include <list>
#include <string>
#include <vector>

namespace microisa {

/// A machine function: its CFG, virtual-register bookkeeping, and stack frame.
class MFunction {
public:
  struct StackObject {
    int Size;
    int Align;
  };

private:
  std::string Name;
  std::list<MBasicBlock> Blocks;
  unsigned BlockCounter = 0;
  std::vector<unsigned> VRegClass;
  std::vector<Register> VRegPhys;
  std::vector<StackObject> StackObjects;
  bool HasCalls = false;

public:
  explicit MFunction(std::string Name) : Name(std::move(Name)) {}

  const std::string &name() const { return Name; }

  MBasicBlock *createBlock(std::string Label) {
    Blocks.emplace_back(BlockCounter++, std::move(Label), this);
    return &Blocks.back();
  }
  std::list<MBasicBlock> &blocks() { return Blocks; }
  const std::list<MBasicBlock> &blocks() const { return Blocks; }
  MBasicBlock *entry() { return Blocks.empty() ? nullptr : &Blocks.front(); }
  unsigned numBlocks() const { return Blocks.size(); }

  Register createVirtualRegister(unsigned RegClassID) {
    unsigned Index = VRegClass.size();
    VRegClass.push_back(RegClassID);
    VRegPhys.push_back(NoRegister);
    return Register::virtual_(Index);
  }
  unsigned numVirtualRegs() const { return VRegClass.size(); }
  unsigned regClassOf(Register V) const {
    assert(V.isVirtual());
    return VRegClass[V.virtualIndex()];
  }
  Register physRegFor(Register V) const {
    assert(V.isVirtual());
    return VRegPhys[V.virtualIndex()];
  }
  void assignPhysReg(Register V, Register Phys) {
    assert(V.isVirtual() && Phys.isPhysical());
    VRegPhys[V.virtualIndex()] = Phys;
  }

  int createStackObject(int Size, int Align) {
    StackObjects.push_back({Size, Align});
    return static_cast<int>(StackObjects.size()) - 1;
  }
  int numStackObjects() const { return static_cast<int>(StackObjects.size()); }
  const StackObject &stackObject(int Index) const { return StackObjects[Index]; }

  bool hasCalls() const { return HasCalls; }
  void setHasCalls(bool V = true) { HasCalls = V; }
};

} // namespace microisa

#endif

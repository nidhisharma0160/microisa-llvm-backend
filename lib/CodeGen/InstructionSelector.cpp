#include "MicroISA/CodeGen/InstructionSelector.h"

#include "MicroISA/MIR/Function.h"
#include "MicroISA/MIR/GenericOpcode.h"
#include "MicroISA/Target/Opcodes.h"
#include "MicroISA/Target/Registers.h"

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace microisa {

namespace {

namespace T = llvm::MicroISA;

Register zero() { return Register::physical(abi::Zero); }

unsigned selectBinary(unsigned GenericOp) {
  switch (GenericOp) {
  case G_ADD:
  case G_PTR_ADD: return T::ADD;
  case G_SUB:     return T::SUB;
  case G_MUL:     return T::MUL;
  case G_AND:     return T::AND;
  case G_OR:      return T::OR;
  case G_XOR:     return T::XOR;
  case G_SHL:     return T::SLL;
  case G_LSHR:    return T::SRL;
  case G_ASHR:    return T::SRA;
  default:        return 0;
  }
}

class SelectorImpl {
  MFunction &MF;
  std::string &Error;
  std::unordered_map<Register, unsigned> UseCount;

  Register newVReg() {
    return MF.createVirtualRegister(llvm::MicroISA::GPRRegClassID);
  }

  void materializeConstant(MBasicBlock &B, Register Def, int64_t Imm) {
    if (Imm >= -32768 && Imm <= 32767) {
      B.append(MInstr(T::ADDI).addDef(Def).addUse(zero()).addImm(Imm));
      return;
    }
    uint32_t V = static_cast<uint32_t>(Imm);
    Register Tmp = newVReg();
    B.append(MInstr(T::LUI).addDef(Tmp).addImm((V >> 16) & 0xffff));
    B.append(MInstr(T::ORI).addDef(Def).addUse(Tmp).addImm(V & 0xffff));
  }

  void standaloneCompare(MBasicBlock &B, Register Def, CondCode CC, Register A,
                         Register Bv) {
    auto slt = [&](Register D, Register X, Register Y) {
      B.append(MInstr(T::SLT).addDef(D).addUse(X).addUse(Y));
    };
    switch (CC) {
    case CondCode::SLT: slt(Def, A, Bv); return;
    case CondCode::SGT: slt(Def, Bv, A); return;
    case CondCode::SLE: {
      Register Tmp = newVReg();
      slt(Tmp, Bv, A);
      B.append(MInstr(T::XORI).addDef(Def).addUse(Tmp).addImm(1));
      return;
    }
    case CondCode::SGE: {
      Register Tmp = newVReg();
      slt(Tmp, A, Bv);
      B.append(MInstr(T::XORI).addDef(Def).addUse(Tmp).addImm(1));
      return;
    }
    case CondCode::EQ:
    case CondCode::NE: {
      Register Diff = newVReg(), Pos = newVReg(), Neg = newVReg();
      B.append(MInstr(T::SUB).addDef(Diff).addUse(A).addUse(Bv));
      slt(Pos, zero(), Diff);
      slt(Neg, Diff, zero());
      if (CC == CondCode::NE) {
        B.append(MInstr(T::OR).addDef(Def).addUse(Pos).addUse(Neg));
      } else {
        Register Or = newVReg();
        B.append(MInstr(T::OR).addDef(Or).addUse(Pos).addUse(Neg));
        B.append(MInstr(T::XORI).addDef(Def).addUse(Or).addImm(1));
      }
      return;
    }
    default:
      Error = "unsupported unsigned comparison";
    }
  }

  bool fusedBranch(MBasicBlock &B, CondCode CC, Register A, Register Bv,
                   MBasicBlock *True, MBasicBlock *False) {
    auto branch = [&](unsigned Op, Register X, Register Y, MBasicBlock *Tgt) {
      B.append(MInstr(Op).addUse(X).addUse(Y).addMBB(Tgt));
    };
    switch (CC) {
    case CondCode::EQ:  branch(T::BEQ, A, Bv, True);  break;
    case CondCode::NE:  branch(T::BNE, A, Bv, True);  break;
    case CondCode::SLT: branch(T::BLT, A, Bv, True);  break;
    case CondCode::SGT: branch(T::BLT, Bv, A, True);  break;
    case CondCode::SLE: branch(T::BLT, Bv, A, False); B.append(MInstr(T::JMP).addMBB(True)); return true;
    case CondCode::SGE: branch(T::BLT, A, Bv, False); B.append(MInstr(T::JMP).addMBB(True)); return true;
    default: return false;
    }
    B.append(MInstr(T::JMP).addMBB(False));
    return true;
  }

  void computeUseCounts() {
    for (MBasicBlock &B : MF.blocks())
      for (MInstr &I : B)
        for (const MOperand &O : I.operands())
          if (O.isUse() && O.reg().isVirtual())
            ++UseCount[O.reg()];
  }

public:
  SelectorImpl(MFunction &MF, std::string &Error) : MF(MF), Error(Error) {}

  void run() {
    computeUseCounts();
    for (MBasicBlock &B : MF.blocks()) {
      std::vector<MInstr> Old;
      for (MInstr &I : B)
        Old.push_back(std::move(I));
      B.instructions().clear();

      for (size_t I = 0; I < Old.size(); ++I) {
        MInstr &G = Old[I];
        unsigned Op = G.opcode();

        if (Op == G_CONSTANT) {
          materializeConstant(B, G.operand(0).reg(), G.operand(1).imm());
          continue;
        }
        if (unsigned Sel = selectBinary(Op)) {
          B.append(MInstr(Sel)
                       .addDef(G.operand(0).reg())
                       .addUse(G.operand(1).reg())
                       .addUse(G.operand(2).reg()));
          continue;
        }
        if (Op == G_ICMP) {
          CondCode CC = static_cast<CondCode>(G.operand(1).imm());
          Register A = G.operand(2).reg(), Bv = G.operand(3).reg();
          Register Def = G.operand(0).reg();
          if (I + 2 < Old.size() && Old[I + 1].opcode() == G_BRCOND &&
              Old[I + 1].operand(0).reg() == Def && UseCount[Def] == 1 &&
              Old[I + 2].opcode() == G_BR) {
            MBasicBlock *True = Old[I + 1].operand(1).mbb();
            MBasicBlock *False = Old[I + 2].operand(0).mbb();
            if (fusedBranch(B, CC, A, Bv, True, False)) {
              I += 2;
              continue;
            }
          }
          standaloneCompare(B, Def, CC, A, Bv);
          continue;
        }
        if (Op == G_BRCOND) {
          B.append(MInstr(T::BNE)
                       .addUse(G.operand(0).reg())
                       .addUse(zero())
                       .addMBB(G.operand(1).mbb()));
          continue;
        }
        if (Op == G_BR) {
          B.append(MInstr(T::JMP).addMBB(G.operand(0).mbb()));
          continue;
        }
        if (Op == G_LOAD) {
          B.append(MInstr(T::LW)
                       .addDef(G.operand(0).reg())
                       .addUse(G.operand(1).reg())
                       .addImm(0));
          continue;
        }
        if (Op == G_STORE && G.operand(1).isReg()) {
          B.append(MInstr(T::SW)
                       .addUse(G.operand(0).reg())
                       .addUse(G.operand(1).reg())
                       .addImm(0));
          continue;
        }
        if (Op == G_CALL) {
          B.append(MInstr(T::CALL).addSymbol(G.operand(0).symbol()));
          continue;
        }
        if (Op == G_RET) {
          MInstr R(T::RET);
          for (const MOperand &O : G.operands())
            R.operands().push_back(O);
          B.append(std::move(R));
          continue;
        }
        // COPY, PHI, IMPLICIT_DEF, G_FRAME_INDEX, G_GLOBAL_VALUE, and
        // frame-index stores survive to later passes unchanged.
        B.append(std::move(G));
      }
    }
  }
};

} // namespace

bool InstructionSelector::run(MFunction &F) {
  Error.clear();
  SelectorImpl(F, Error).run();
  return true;
}

} // namespace microisa

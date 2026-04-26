#include "MicroISA/CodeGen/IRTranslator.h"

#include "MicroISA/CodeGen/CallLowering.h"
#include "MicroISA/MIR/Function.h"
#include "MicroISA/MIR/GenericOpcode.h"
#include "MicroISA/MIR/InstrProperties.h"
#include "MicroISA/Target/Registers.h"

#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/CFG.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/DataLayout.h"
#include "llvm/IR/DerivedTypes.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/GetElementPtrTypeIterator.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/Module.h"

#include <string>
#include <unordered_map>

namespace microisa {

namespace {

namespace L = llvm;

bool isI32(const L::Type *T) {
  return T->isIntegerTy(32);
}
bool isSupportedScalar(const L::Type *T) {
  return T->isIntegerTy(32) || T->isIntegerTy(1) || T->isPointerTy();
}

CondCode condFromICmp(L::CmpInst::Predicate P) {
  switch (P) {
  case L::CmpInst::ICMP_EQ:  return CondCode::EQ;
  case L::CmpInst::ICMP_NE:  return CondCode::NE;
  case L::CmpInst::ICMP_SLT: return CondCode::SLT;
  case L::CmpInst::ICMP_SLE: return CondCode::SLE;
  case L::CmpInst::ICMP_SGT: return CondCode::SGT;
  case L::CmpInst::ICMP_SGE: return CondCode::SGE;
  case L::CmpInst::ICMP_ULT: return CondCode::ULT;
  case L::CmpInst::ICMP_ULE: return CondCode::ULE;
  case L::CmpInst::ICMP_UGT: return CondCode::UGT;
  case L::CmpInst::ICMP_UGE: return CondCode::UGE;
  default:                   return CondCode::EQ;
  }
}

unsigned genericBinOp(unsigned IROpcode, bool &Ok) {
  Ok = true;
  switch (IROpcode) {
  case L::Instruction::Add:  return G_ADD;
  case L::Instruction::Sub:  return G_SUB;
  case L::Instruction::Mul:  return G_MUL;
  case L::Instruction::And:  return G_AND;
  case L::Instruction::Or:   return G_OR;
  case L::Instruction::Xor:  return G_XOR;
  case L::Instruction::Shl:  return G_SHL;
  case L::Instruction::LShr: return G_LSHR;
  case L::Instruction::AShr: return G_ASHR;
  default:                   Ok = false; return G_INVALID;
  }
}

class TranslatorImpl {
  const L::Function &F;
  const L::DataLayout &DL;
  MFunction &MF;
  std::unordered_map<const L::Value *, Register> ValueMap;
  std::unordered_map<const L::BasicBlock *, MBasicBlock *> BlockMap;
  std::unordered_map<const L::AllocaInst *, int> AllocaSlot;
  MBasicBlock *CurMBB = nullptr;
  std::string Error;

  Register newVReg() {
    return MF.createVirtualRegister(L::MicroISA::GPRRegClassID);
  }

  void fail(const std::string &Msg) {
    if (Error.empty())
      Error = Msg;
  }

  MInstr &emit(unsigned Opcode) { return CurMBB->append(MInstr(Opcode)); }

  Register materializeConstant(int64_t Value, MBasicBlock &Into,
                               MBasicBlock::iterator Pos) {
    Register V = newVReg();
    MInstr C(G_CONSTANT);
    C.addDef(V).addImm(Value);
    Into.insert(Pos, std::move(C));
    return V;
  }

  Register getReg(const L::Value *Val) {
    if (auto *CI = L::dyn_cast<L::ConstantInt>(Val))
      return materializeConstant(CI->getSExtValue(), *CurMBB, CurMBB->end());
    if (L::isa<L::ConstantPointerNull>(Val))
      return materializeConstant(0, *CurMBB, CurMBB->end());
    if (L::isa<L::UndefValue>(Val)) {
      Register V = newVReg();
      emit(IMPLICIT_DEF).addDef(V);
      return V;
    }
    if (auto *GV = L::dyn_cast<L::GlobalValue>(Val)) {
      Register V = newVReg();
      emit(G_GLOBAL_VALUE).addDef(V).addSymbol(GV->getName().str());
      return V;
    }
    auto It = ValueMap.find(Val);
    if (It != ValueMap.end())
      return It->second;
    fail("unsupported operand");
    return newVReg();
  }

  // Address of a getelementptr, supporting a folded constant offset plus at
  // most one variable index (covers scalar/array indexing and struct fields).
  Register lowerGEP(const L::GetElementPtrInst &GEP) {
    Register Base = getReg(GEP.getPointerOperand());
    L::APInt ConstOff(64, 0);
    if (GEP.accumulateConstantOffset(DL, ConstOff)) {
      int64_t Off = ConstOff.getSExtValue();
      if (Off == 0)
        return Base;
      Register OffReg = materializeConstant(Off, *CurMBB, CurMBB->end());
      Register Addr = newVReg();
      emit(G_PTR_ADD).addDef(Addr).addUse(Base).addUse(OffReg);
      return Addr;
    }

    int64_t ConstBytes = 0;
    Register VarTerm = NoRegister;
    unsigned VarCount = 0;
    for (auto GTI = L::gep_type_begin(GEP), GTE = L::gep_type_end(GEP);
         GTI != GTE; ++GTI) {
      const L::Value *Idx = GTI.getOperand();
      if (L::StructType *ST = GTI.getStructTypeOrNull()) {
        unsigned Field = L::cast<L::ConstantInt>(Idx)->getZExtValue();
        ConstBytes += DL.getStructLayout(ST)->getElementOffset(Field);
        continue;
      }
      uint64_t Stride = DL.getTypeAllocSize(GTI.getIndexedType()).getFixedSize();
      if (auto *CI = L::dyn_cast<L::ConstantInt>(Idx)) {
        ConstBytes += CI->getSExtValue() * static_cast<int64_t>(Stride);
        continue;
      }
      if (++VarCount > 1) {
        fail("getelementptr with multiple variable indices");
        return Base;
      }
      Register IdxReg = getReg(Idx);
      Register StrideReg =
          materializeConstant(static_cast<int64_t>(Stride), *CurMBB, CurMBB->end());
      VarTerm = newVReg();
      emit(G_MUL).addDef(VarTerm).addUse(IdxReg).addUse(StrideReg);
    }

    Register OffReg;
    if (VarTerm.isValid() && ConstBytes != 0) {
      Register CB = materializeConstant(ConstBytes, *CurMBB, CurMBB->end());
      OffReg = newVReg();
      emit(G_ADD).addDef(OffReg).addUse(VarTerm).addUse(CB);
    } else if (VarTerm.isValid()) {
      OffReg = VarTerm;
    } else if (ConstBytes != 0) {
      OffReg = materializeConstant(ConstBytes, *CurMBB, CurMBB->end());
    } else {
      return Base;
    }
    Register Addr = newVReg();
    emit(G_PTR_ADD).addDef(Addr).addUse(Base).addUse(OffReg);
    return Addr;
  }

  void translate(const L::Instruction &I) {
    if (auto *BO = L::dyn_cast<L::BinaryOperator>(&I)) {
      bool Ok;
      unsigned Op = genericBinOp(BO->getOpcode(), Ok);
      if (!Ok || !isI32(BO->getType()))
        return fail("unsupported binary operator");
      Register A = getReg(BO->getOperand(0));
      Register B = getReg(BO->getOperand(1));
      emit(Op).addDef(ValueMap[&I]).addUse(A).addUse(B);
      return;
    }
    if (auto *IC = L::dyn_cast<L::ICmpInst>(&I)) {
      Register Lhs = getReg(IC->getOperand(0));
      Register Rhs = getReg(IC->getOperand(1));
      MInstr &M = emit(G_ICMP);
      M.addDef(ValueMap[&I])
          .addImm(static_cast<int64_t>(condFromICmp(IC->getPredicate())));
      M.addUse(Lhs).addUse(Rhs);
      return;
    }
    if (auto *LD = L::dyn_cast<L::LoadInst>(&I)) {
      if (!isI32(LD->getType()))
        return fail("unsupported load type");
      Register Ptr = getReg(LD->getPointerOperand());
      emit(G_LOAD).addDef(ValueMap[&I]).addUse(Ptr);
      return;
    }
    if (auto *ST = L::dyn_cast<L::StoreInst>(&I)) {
      if (!isI32(ST->getValueOperand()->getType()))
        return fail("unsupported store type");
      Register Val = getReg(ST->getValueOperand());
      Register Ptr = getReg(ST->getPointerOperand());
      emit(G_STORE).addUse(Val).addUse(Ptr);
      return;
    }
    if (auto *GEP = L::dyn_cast<L::GetElementPtrInst>(&I)) {
      ValueMap[&I] = lowerGEP(*GEP);
      return;
    }
    if (auto *CI = L::dyn_cast<L::CastInst>(&I)) {
      // i1<->i32 and pointer bitcasts are modelled as copies.
      if (isSupportedScalar(CI->getType()) &&
          isSupportedScalar(CI->getOperand(0)->getType())) {
        Register Src = getReg(CI->getOperand(0));
        emit(COPY).addDef(ValueMap[&I]).addUse(Src);
        return;
      }
      return fail("unsupported cast");
    }
    if (auto *BR = L::dyn_cast<L::BranchInst>(&I)) {
      if (BR->isUnconditional()) {
        emit(G_BR).addMBB(BlockMap[BR->getSuccessor(0)]);
      } else {
        Register Cond = getReg(BR->getCondition());
        emit(G_BRCOND).addUse(Cond).addMBB(BlockMap[BR->getSuccessor(0)]);
        emit(G_BR).addMBB(BlockMap[BR->getSuccessor(1)]);
      }
      return;
    }
    if (auto *RI = L::dyn_cast<L::ReturnInst>(&I)) {
      if (L::Value *RV = RI->getReturnValue()) {
        Register Reg = getReg(RV);
        Register Ret = Register::physical(returnValueRegister());
        emit(COPY).addDef(Ret).addUse(Reg);
        emit(G_RET).addUse(Ret);
      } else {
        emit(G_RET);
      }
      return;
    }
    if (auto *Call = L::dyn_cast<L::CallInst>(&I)) {
      const L::Function *Callee = Call->getCalledFunction();
      if (!Callee)
        return fail("indirect call");
      MF.setHasCalls();
      auto Locs = lowerIntegerArguments(Call->arg_size());
      for (unsigned A = 0; A < Call->arg_size(); ++A) {
        Register Arg = getReg(Call->getArgOperand(A));
        if (Locs[A].InRegister)
          emit(COPY).addDef(Register::physical(Locs[A].PhysReg)).addUse(Arg);
        else
          emit(G_STORE).addUse(Arg).addFrameIndex(
              MF.createStackObject(4, 4));
      }
      emit(G_CALL).addSymbol(Callee->getName().str());
      if (!Call->getType()->isVoidTy() && isI32(Call->getType()))
        emit(COPY).addDef(ValueMap[&I]).addUse(
            Register::physical(returnValueRegister()));
      return;
    }
    if (L::isa<L::AllocaInst>(&I))
      return; // address materialized lazily via G_FRAME_INDEX in pass 1

    fail("unsupported instruction");
  }

  void lowerFormalArguments() {
    CurMBB = MF.entry();
    auto Locs = lowerIntegerArguments(F.arg_size());
    unsigned Idx = 0;
    for (const L::Argument &A : F.args()) {
      if (!isSupportedScalar(A.getType())) {
        fail("unsupported argument type");
        return;
      }
      Register Dst = ValueMap[&A];
      if (Locs[Idx].InRegister) {
        emit(COPY).addDef(Dst).addUse(Register::physical(Locs[Idx].PhysReg));
      } else {
        int Slot = MF.createStackObject(4, 4);
        emit(G_LOAD).addDef(Dst).addFrameIndex(Slot);
      }
      ++Idx;
    }
  }

  void wirePhis() {
    for (const L::BasicBlock &BB : F) {
      MBasicBlock *MBB = BlockMap[&BB];
      std::vector<MInstr> Phis;
      for (const L::PHINode &Phi : BB.phis()) {
        if (!isSupportedScalar(Phi.getType())) {
          fail("unsupported phi type");
          return;
        }
        MInstr M(PHI);
        M.addDef(ValueMap[&Phi]);
        for (unsigned K = 0; K < Phi.getNumIncomingValues(); ++K) {
          MBasicBlock *Pred = BlockMap[Phi.getIncomingBlock(K)];
          Register In = phiInputReg(Phi.getIncomingValue(K), *Pred);
          M.addUse(In).addMBB(Pred);
        }
        Phis.push_back(std::move(M));
      }
      for (auto It = Phis.rbegin(); It != Phis.rend(); ++It)
        MBB->insert(MBB->begin(), std::move(*It));
    }
  }

  Register phiInputReg(const L::Value *Val, MBasicBlock &Pred) {
    auto Term = Pred.firstTerminator(
        [](const MInstr &I) { return microisa::isTerminator(I.opcode()); });
    if (auto *CI = L::dyn_cast<L::ConstantInt>(Val))
      return materializeConstant(CI->getSExtValue(), Pred, Term);
    if (L::isa<L::ConstantPointerNull>(Val))
      return materializeConstant(0, Pred, Term);
    auto It = ValueMap.find(Val);
    if (It != ValueMap.end())
      return It->second;
    fail("unsupported phi input");
    return newVReg();
  }

public:
  TranslatorImpl(const L::Function &F, MFunction &MF)
      : F(F), DL(F.getParent()->getDataLayout()), MF(MF) {}

  bool run() {
    for (const L::BasicBlock &BB : F)
      BlockMap[&BB] = MF.createBlock(BB.hasName() ? BB.getName().str() : "");
    for (const L::BasicBlock &BB : F)
      for (const L::BasicBlock *S : L::successors(&BB))
        BlockMap[&BB]->addSuccessor(BlockMap[S]);

    for (const L::Argument &A : F.args())
      ValueMap[&A] = newVReg();
    for (const L::BasicBlock &BB : F)
      for (const L::Instruction &I : BB) {
        if (auto *AI = L::dyn_cast<L::AllocaInst>(&I)) {
          uint64_t Size = DL.getTypeAllocSize(AI->getAllocatedType()).getFixedSize();
          int Slot = MF.createStackObject(static_cast<int>(Size), 4);
          Register Addr = MF.createVirtualRegister(L::MicroISA::GPRRegClassID);
          ValueMap[AI] = Addr;
          AllocaSlot[AI] = Slot;
          continue;
        }
        if (!I.getType()->isVoidTy() && isSupportedScalar(I.getType()))
          ValueMap[&I] = newVReg();
      }

    lowerFormalArguments();

    for (const L::BasicBlock &BB : F) {
      CurMBB = BlockMap[&BB];
      for (const auto &[AI, Slot] : AllocaSlot)
        if (AI->getParent() == &BB)
          CurMBB->append(
              MInstr(G_FRAME_INDEX).addDef(ValueMap[AI]).addFrameIndex(Slot));
      for (const L::Instruction &I : BB) {
        if (L::isa<L::PHINode>(&I))
          continue;
        translate(I);
        if (!Error.empty())
          return false;
      }
    }

    wirePhis();
    return Error.empty();
  }

  std::string error() const { return Error; }
};

} // namespace

IRTranslator::Result IRTranslator::translate(const L::Function &F) {
  Result R;
  R.Func = std::make_unique<MFunction>(F.getName().str());
  TranslatorImpl Impl(F, *R.Func);
  if (!Impl.run())
    R.Error = Impl.error();
  return R;
}

} // namespace microisa

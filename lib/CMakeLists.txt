add_library(MicroISACodeGen STATIC
  MIR/GenericOpcode.cpp
  MIR/InstrProperties.cpp
  Target/TargetInfo.cpp
  Analysis/DominatorTree.cpp
  Analysis/Liveness.cpp
  CodeGen/AsmPrinter.cpp
  CodeGen/CallLowering.cpp
  CodeGen/Cleanup.cpp
  CodeGen/IRTranslator.cpp
  CodeGen/InstructionSelector.cpp
  CodeGen/Legalizer.cpp
  CodeGen/ListScheduler.cpp
  CodeGen/MachineVerifier.cpp
  CodeGen/RegisterAllocator.cpp
  CodeGen/SSADestruction.cpp
  Support/MIRPrinter.cpp
)

add_dependencies(MicroISACodeGen MicroISATableGen)

target_include_directories(MicroISACodeGen PUBLIC
  ${CMAKE_SOURCE_DIR}/include
  ${MICROISA_GENERATED_INCLUDE_DIR}
)

target_link_libraries(MicroISACodeGen PUBLIC LLVM)

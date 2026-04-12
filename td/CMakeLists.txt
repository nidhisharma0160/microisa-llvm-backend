if(NOT LLVM_TABLEGEN_EXE)
  find_program(LLVM_TABLEGEN_EXE NAMES llvm-tblgen-14 llvm-tblgen
               HINTS ${LLVM_TOOLS_BINARY_DIR})
endif()

list(APPEND LLVM_TABLEGEN_FLAGS -I ${LLVM_INCLUDE_DIRS} -I ${CMAKE_CURRENT_SOURCE_DIR})

set(LLVM_TARGET_DEFINITIONS MicroISA.td)
tablegen(LLVM MicroISAGenRegisterInfo.inc -gen-register-info)
tablegen(LLVM MicroISAGenInstrInfo.inc -gen-instr-info)
add_public_tablegen_target(MicroISATableGen)

set(MICROISA_GENERATED_INCLUDE_DIR ${CMAKE_CURRENT_BINARY_DIR}
    CACHE INTERNAL "Directory holding tablegen-generated headers")

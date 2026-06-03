add_executable(microisa-unit
  unit/TestFramework.cpp
  unit/TestMain.cpp
  unit/DominatorTreeTest.cpp
  unit/LivenessTest.cpp
  unit/VerifierTest.cpp
  unit/SchedulerTest.cpp
)
target_link_libraries(microisa-unit PRIVATE MicroISACodeGen)
add_test(NAME unit COMMAND microisa-unit)

# End-to-end IR -> assembly checks driven by FileCheck.
find_program(FILECHECK NAMES FileCheck-14 FileCheck)
if(FILECHECK)
  file(GLOB CODEGEN_TESTS ${CMAKE_CURRENT_SOURCE_DIR}/codegen/*.ll)
  foreach(SRC ${CODEGEN_TESTS})
    get_filename_component(NAME_WE ${SRC} NAME_WE)
    add_test(NAME codegen_${NAME_WE}
             COMMAND bash -c
             "$<TARGET_FILE:microisa-llc> --verify ${SRC} | ${FILECHECK} ${SRC}")
  endforeach()
else()
  message(STATUS "FileCheck not found; skipping codegen tests")
endif()

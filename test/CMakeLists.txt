add_executable(microisa-unit
  unit/TestFramework.cpp
  unit/TestMain.cpp
  unit/DominatorTreeTest.cpp
  unit/LivenessTest.cpp
  unit/VerifierTest.cpp
)
target_link_libraries(microisa-unit PRIVATE MicroISACodeGen)
add_test(NAME unit COMMAND microisa-unit)

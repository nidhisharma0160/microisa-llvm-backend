#include "TestFramework.h"

#include <iostream>

namespace microtest {

std::vector<TestCase> &registry() {
  static std::vector<TestCase> Tests;
  return Tests;
}

int runAll() {
  unsigned Passed = 0, Failed = 0;
  for (const TestCase &T : registry()) {
    try {
      T.Body();
      ++Passed;
      std::cout << "[ ok ] " << T.Name << "\n";
    } catch (const AssertionFailure &F) {
      ++Failed;
      std::cout << "[fail] " << T.Name << "\n       " << F.Message << "\n";
    } catch (const std::exception &E) {
      ++Failed;
      std::cout << "[fail] " << T.Name << " (exception: " << E.what() << ")\n";
    }
  }
  std::cout << "\n" << Passed << " passed, " << Failed << " failed\n";
  return Failed == 0 ? 0 : 1;
}

} // namespace microtest

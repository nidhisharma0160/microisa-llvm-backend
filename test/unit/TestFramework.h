#ifndef MICROISA_TEST_FRAMEWORK_H
#define MICROISA_TEST_FRAMEWORK_H

#include <functional>
#include <string>
#include <vector>

namespace microtest {

struct AssertionFailure {
  std::string Message;
};

struct TestCase {
  std::string Name;
  std::function<void()> Body;
};

std::vector<TestCase> &registry();
int runAll();

struct Registrar {
  Registrar(std::string Name, std::function<void()> Body) {
    registry().push_back({std::move(Name), std::move(Body)});
  }
};

} // namespace microtest

#define MICROISA_TEST(Name)                                                    \
  static void Name();                                                          \
  static microtest::Registrar Registrar_##Name(#Name, Name);                   \
  static void Name()

#define REQUIRE(Cond)                                                          \
  do {                                                                         \
    if (!(Cond))                                                               \
      throw microtest::AssertionFailure{std::string(__FILE__) + ":" +          \
                                        std::to_string(__LINE__) +             \
                                        ": REQUIRE(" #Cond ")"};               \
  } while (0)

#define REQUIRE_EQ(A, B)                                                       \
  do {                                                                         \
    if (!((A) == (B)))                                                         \
      throw microtest::AssertionFailure{std::string(__FILE__) + ":" +          \
                                        std::to_string(__LINE__) +             \
                                        ": REQUIRE_EQ(" #A ", " #B ")"};        \
  } while (0)

#endif

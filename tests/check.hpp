#pragma once

// Minimal dependency-free test helper shared by the test executables.
#include <iostream>

namespace tests {
inline int failures = 0;
}

#define CHECK(cond)                                                           \
  do {                                                                        \
    if (!(cond)) {                                                            \
      std::cerr << __FILE__ << ':' << __LINE__ << ": CHECK failed: " << #cond \
                << '\n';                                                      \
      ++::tests::failures;                                                    \
    }                                                                         \
  } while (false)

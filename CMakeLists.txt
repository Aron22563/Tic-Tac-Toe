cmake_minimum_required(VERSION 3.12)

project(Tic-Tac-Toe LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Curses REQUIRED)

# Game rules, independent of any UI.
add_library(ttt_core src/board.cpp src/game.cpp src/protocol.cpp)
target_include_directories(ttt_core PUBLIC include)
target_compile_options(ttt_core PRIVATE -Wall -Wextra -Wpedantic)

# POSIX TCP transport for playing against another machine.
add_library(ttt_net src/net.cpp)
target_include_directories(ttt_net PUBLIC src)
target_compile_options(ttt_net PRIVATE -Wall -Wextra -Wpedantic)

# Interactive ncurses front end.
add_executable(tic-tac-toe src/main.cpp src/ui.cpp)
target_include_directories(tic-tac-toe PRIVATE ${CURSES_INCLUDE_DIRS})
target_link_libraries(tic-tac-toe PRIVATE ttt_core ttt_net ${CURSES_LIBRARIES})
target_compile_options(tic-tac-toe PRIVATE -Wall -Wextra -Wpedantic)

include(CTest)
if(BUILD_TESTING)
  add_executable(ttt_tests tests/test_game.cpp)
  target_link_libraries(ttt_tests PRIVATE ttt_core)
  target_compile_options(ttt_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME ttt_tests COMMAND ttt_tests)

  add_executable(ttt_net_tests tests/test_net.cpp)
  target_link_libraries(ttt_net_tests PRIVATE ttt_net)
  target_compile_options(ttt_net_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME ttt_net_tests COMMAND ttt_net_tests)
endif()

cmake_minimum_required(VERSION 3.16)
project(sis VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED IMPORTED_TARGET libpqxx)

# Everything except main() goes into a library, so the tests can link it too.
add_library(sis_core STATIC
  src/config.cpp
  src/database.cpp
  src/cli_args.cpp
  src/student_repository.cpp
  src/validation.cpp
  src/logger.cpp
)
target_include_directories(sis_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(sis_core PUBLIC PkgConfig::PQXX)
target_compile_options(sis_core PRIVATE -Wall -Wextra -Wpedantic)

add_executable(sis src/main.cpp)
target_link_libraries(sis PRIVATE sis_core)
target_compile_options(sis PRIVATE -Wall -Wextra -Wpedantic)

# ---------- tests ----------
# Unit tests run anywhere; integration tests need PostgreSQL (DB_* variables)
# and are skipped otherwise. Run with:  ctest --test-dir build --output-on-failure
option(SIS_BUILD_TESTS "Build unit and integration tests (needs GoogleTest)" ON)

if(SIS_BUILD_TESTS)
  find_package(GTest)
  if(GTest_FOUND)
    enable_testing()
    include(GoogleTest)

    add_executable(sis_tests
      tests/test_validation.cpp
      tests/test_repository.cpp
    )
    target_link_libraries(sis_tests PRIVATE sis_core GTest::gtest GTest::gtest_main)
    gtest_discover_tests(sis_tests DISCOVERY_MODE PRE_TEST)
  else()
    message(STATUS "GoogleTest not found - tests are not built (apt install libgtest-dev)")
  endif()
endif()

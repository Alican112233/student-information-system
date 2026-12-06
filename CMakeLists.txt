cmake_minimum_required(VERSION 3.16)
project(sis VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED IMPORTED_TARGET libpqxx)

add_executable(sis
  src/main.cpp
  src/config.cpp
  src/database.cpp
)

target_include_directories(sis PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(sis PRIVATE PkgConfig::PQXX)
target_compile_options(sis PRIVATE -Wall -Wextra -Wpedantic)

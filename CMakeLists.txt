cmake_minimum_required(VERSION 3.16)

project(HACKATHON_SQUAD LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

add_executable(hackathon_squad
  src/main.cpp
)

target_compile_options(hackathon_squad PRIVATE
  -O3
  -Wall
  -Wextra
  -Wshadow
  -Wpedantic
)

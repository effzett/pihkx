cmake_minimum_required(VERSION 3.21)

# Versionsnummer: hier pflegen. Der Release-Build setzt sie aus dem Git-Tag
# (cmake -DPIHKX_VERSION=x.y.z).
set(PIHKX_VERSION "0.1.0" CACHE STRING "Versionsnummer von PIHKX")

project(PIHKX VERSION ${PIHKX_VERSION} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(PIHKX_BUILD_APP "Qt-Anwendung bauen" ON)
option(PIHKX_BUILD_TESTS "Tests bauen" ON)

if(MSVC)
    add_compile_options(/W4 /utf-8 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Rechenkern (reines C++17, ohne Qt)
add_library(pihkx_core STATIC
    src/core/noten.h
    src/core/noten.cpp
    src/core/regelwerk.h
    src/core/regelwerk.cpp
    src/core/rechner.h
    src/core/rechner.cpp
)
target_include_directories(pihkx_core PUBLIC src/core)

# ---------------------------------------------------------------------------
if(PIHKX_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(PIHKX_BUILD_APP)
    add_subdirectory(src/app)
endif()

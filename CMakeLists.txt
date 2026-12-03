cmake_minimum_required(VERSION 3.21)

# Versionsnummer: hier pflegen. Der Release-Build setzt sie aus dem Git-Tag
# (cmake -DPIHKX_VERSION=x.y.z).
set(PIHKX_VERSION "1.3.0" CACHE STRING "Versionsnummer von PIHKX")

project(PIHKX VERSION ${PIHKX_VERSION} LANGUAGES CXX)

# Build-Kennung für Testbuilds (leer = Release). Die CI setzt sie bei Builds
# ohne Tag auf "dev.<Lauf>+<Commit>"; lokal wird der Git-Commit verwendet.
if(NOT DEFINED PIHKX_BUILD)
    find_package(Git QUIET)
    set(_pihkx_build "lokal")
    if(GIT_FOUND)
        execute_process(COMMAND ${GIT_EXECUTABLE} rev-parse --short HEAD
                        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
                        OUTPUT_VARIABLE _pihkx_hash OUTPUT_STRIP_TRAILING_WHITESPACE
                        ERROR_QUIET RESULT_VARIABLE _pihkx_git_rc)
        if(_pihkx_git_rc EQUAL 0 AND _pihkx_hash)
            set(_pihkx_build "lokal+${_pihkx_hash}")
        endif()
    endif()
    set(PIHKX_BUILD "${_pihkx_build}" CACHE STRING "Build-Kennung (leer für Releases)")
endif()
if(PIHKX_BUILD)
    set(PIHKX_VERSION_ANZEIGE "${PIHKX_VERSION}-${PIHKX_BUILD}")
else()
    set(PIHKX_VERSION_ANZEIGE "${PIHKX_VERSION}")
endif()
message(STATUS "PIHKX ${PIHKX_VERSION_ANZEIGE}")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(PIHKX_BUILD_APP "Qt-Anwendung bauen (benötigt Qt 6)" ON)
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
# Daten (Prüferliste, Prüflingsdatei) – benötigt Qt Core
if(PIHKX_BUILD_APP)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Core Widgets)
    qt_standard_project_setup()

    # Qt 6.8 (FindWrapOpenGL) linkt auf macOS fest "-framework AGL"; das
    # macOS-26-SDK hat AGL nicht mehr -> "ld: framework 'AGL' not found".
    # PIHKX nutzt kein OpenGL, AGL wird daher aus dem Ziel entfernt.
    if(APPLE AND TARGET WrapOpenGL::WrapOpenGL)
        get_target_property(_pihkx_gl_libs WrapOpenGL::WrapOpenGL INTERFACE_LINK_LIBRARIES)
        if(_pihkx_gl_libs)
            list(FILTER _pihkx_gl_libs EXCLUDE REGEX "AGL")
            set_target_properties(WrapOpenGL::WrapOpenGL PROPERTIES INTERFACE_LINK_LIBRARIES "${_pihkx_gl_libs}")
        endif()
    endif()

    add_library(pihkx_daten STATIC
        src/daten/jsondatei.h
        src/daten/jsondatei.cpp
        src/daten/pruefer.h
        src/daten/pruefer.cpp
        src/daten/pruefling.h
        src/daten/pruefling.cpp
        src/daten/ausgabeblatt.h
        src/daten/ausgabeblatt.cpp
        src/daten/bericht.h
        src/daten/bericht.cpp
        src/daten/einstellungen.h
        src/daten/einstellungen.cpp
        src/daten/pruefungsuhr.h
        src/daten/sitzung.h
        src/daten/sitzung.cpp
    )
    target_include_directories(pihkx_daten PUBLIC src/daten)
    target_link_libraries(pihkx_daten PUBLIC pihkx_core Qt6::Core)
endif()

# ---------------------------------------------------------------------------
if(PIHKX_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(PIHKX_BUILD_APP)
    add_subdirectory(src/app)
endif()

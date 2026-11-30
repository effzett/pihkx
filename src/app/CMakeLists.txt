find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

configure_file(version.h.in ${CMAKE_CURRENT_BINARY_DIR}/version.h @ONLY)

set(PIHKX_APP_SOURCES
    main.cpp
    hauptfenster.h
    hauptfenster.cpp
)

if(APPLE)
    set(PIHKX_ICON ${CMAKE_SOURCE_DIR}/resources/pihkx.icns)
    set_source_files_properties(${PIHKX_ICON} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    list(APPEND PIHKX_APP_SOURCES ${PIHKX_ICON})
elseif(WIN32)
    list(APPEND PIHKX_APP_SOURCES ${CMAKE_SOURCE_DIR}/resources/pihkx.rc)
endif()

qt_add_executable(PIHKX ${PIHKX_APP_SOURCES})
target_include_directories(PIHKX PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(PIHKX PRIVATE pihkx_core Qt6::Widgets)

if(APPLE)
    # Qt 6.8 + macOS-26-SDK: __yield ist ohne <arm_acle.h> nicht deklariert
    # (in PIHK 3 als macos_compat.h gelöst)
    target_compile_options(PIHKX PRIVATE "SHELL:-include arm_acle.h")
endif()

set_target_properties(PIHKX PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
    MACOSX_BUNDLE_BUNDLE_NAME "PIHKX"
    MACOSX_BUNDLE_GUI_IDENTIFIER "de.zenmeister.pihkx"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_ICON_FILE "pihkx.icns"
    MACOSX_BUNDLE_COPYRIGHT "Frank Zimmermann, LGPL-3.0"
)

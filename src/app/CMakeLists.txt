configure_file(version.h.in ${CMAKE_CURRENT_BINARY_DIR}/version.h @ONLY)

set(PIHKX_APP_SOURCES
    main.cpp
    hauptfenster.h
    hauptfenster.cpp
    prueferdialog.h
    prueferdialog.cpp
    pdfausgabe.h
    pdfausgabe.cpp
    ankreuzfeld.h
    einstellungendialog.h
    einstellungendialog.cpp
    pruefungstimer.h
    pruefungstimer.cpp
    ansicht.h
    ansicht.cpp
    standardansicht.h
    standardansicht.cpp
    tabellenansicht.h
    tabellenansicht.cpp
    notenskalaansicht.h
    notenskalaansicht.cpp
    kartenansicht.h
    kartenansicht.cpp
    dashboardansicht.h
    dashboardansicht.cpp
    bogenansicht.h
    bogenansicht.cpp
    simulationsfenster.h
    simulationsfenster.cpp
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
target_link_libraries(PIHKX PRIVATE pihkx_core pihkx_daten Qt6::Widgets)

# Fenstersymbol (Windows/Linux; macOS nimmt das Bundle-Icon)
qt_add_resources(PIHKX "symbole" PREFIX "/symbole" BASE "${CMAKE_SOURCE_DIR}/resources" FILES "${CMAKE_SOURCE_DIR}/resources/pihkx-256.png")

# Regularien (Text der FIAusbV) und Handbuch (PDF, falls schon gebaut) einbetten
qt_add_resources(PIHKX "regularien" PREFIX "/regularien" BASE "${CMAKE_SOURCE_DIR}/resources/regularien"
    FILES "${CMAKE_SOURCE_DIR}/resources/regularien/fiausbv.html")
if(EXISTS "${CMAKE_SOURCE_DIR}/docs/handbuch/pihkx.pdf")
    qt_add_resources(PIHKX "handbuch" PREFIX "/handbuch" BASE "${CMAKE_SOURCE_DIR}/docs/handbuch"
        FILES "${CMAKE_SOURCE_DIR}/docs/handbuch/pihkx.pdf")
else()
    message(STATUS "docs/handbuch/pihkx.pdf fehlt - Handbuch wird nicht eingebettet")
endif()

# Qt-eigene deutsche Texte (Knöpfe wie "Abbrechen") einbetten, falls vorhanden
find_file(PIHKX_QTBASE_DE qtbase_de.qm
    PATHS "${QT6_INSTALL_PREFIX}/translations" "${QT6_INSTALL_PREFIX}/share/qt6/translations"
          /usr/share/qt6/translations
    NO_DEFAULT_PATH NO_CACHE)
if(PIHKX_QTBASE_DE)
    message(STATUS "Qt-Uebersetzung: ${PIHKX_QTBASE_DE}")
    get_filename_component(PIHKX_QTBASE_DE_DIR "${PIHKX_QTBASE_DE}" DIRECTORY)
    qt_add_resources(PIHKX "uebersetzung" PREFIX "/i18n" BASE "${PIHKX_QTBASE_DE_DIR}" FILES "${PIHKX_QTBASE_DE}")
else()
    message(STATUS "Qt-Uebersetzung qtbase_de.qm nicht gefunden - Standardknoepfe bleiben englisch")
endif()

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

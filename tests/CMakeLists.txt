add_executable(test_rechner test_rechner.cpp)
target_link_libraries(test_rechner PRIVATE pihkx_core)
add_test(NAME rechner COMMAND test_rechner)

add_executable(test_vergleich_pihk3
    test_vergleich_pihk3.cpp
    legacy/legacy_pihk3.h
    legacy/legacy_pihk3.cpp
)
target_include_directories(test_vergleich_pihk3 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(test_vergleich_pihk3 PRIVATE pihkx_core)
add_test(NAME vergleich_pihk3 COMMAND test_vergleich_pihk3)
set_tests_properties(vergleich_pihk3 PROPERTIES TIMEOUT 1800)

if(TARGET pihkx_daten)
    add_executable(test_daten test_daten.cpp)
    target_link_libraries(test_daten PRIVATE pihkx_daten)
    add_test(NAME daten COMMAND test_daten)
endif()

# Versionsnummer in CMakeLists.txt, Handbuch und CHANGELOG.md gleich?
add_test(NAME versionen
         COMMAND ${CMAKE_COMMAND} -DVERSION=${PROJECT_VERSION} -DQUELLE=${PROJECT_SOURCE_DIR}
                 -P ${PROJECT_SOURCE_DIR}/cmake/pruefe_versionen.cmake)

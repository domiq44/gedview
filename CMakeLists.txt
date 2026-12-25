cmake_minimum_required(VERSION 3.16)
project(gedview C)

enable_testing()

# Exporter compile_commands.json pour clang-tidy et autres outils
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---------------------------------------------------------------------------
# Options de build
# ---------------------------------------------------------------------------
option(ENABLE_COVERAGE  "Activer la couverture gcov" OFF)
option(ENABLE_SANITIZE  "Activer AddressSanitizer/UndefinedBehaviorSanitizer" OFF)
option(WINDOWS          "Build for Windows (MSYS2/MinGW)" OFF)

# ---------------------------------------------------------------------------
# Dépendances
# ---------------------------------------------------------------------------
find_package(PkgConfig REQUIRED)
if(WINDOWS)
    pkg_check_modules(NCURSES REQUIRED IMPORTED_TARGET ncursesw)
else()
    pkg_check_modules(NCURSES REQUIRED IMPORTED_TARGET ncursesw)
endif()

# ---------------------------------------------------------------------------
# Drapeaux de compilation communs
# ---------------------------------------------------------------------------
set(COMMON_CFLAGS "-Wall" "-Wextra")
set(COMMON_INCLUDES "${CMAKE_SOURCE_DIR}/include" "${CMAKE_SOURCE_DIR}/tests")

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
# Les sources utilisent PATH_MAX, readlink, etc. qui nécessitent _DEFAULT_SOURCE.
add_compile_definitions(_DEFAULT_SOURCE)
if(WINDOWS)
    add_compile_definitions(_WIN32)
endif()

if(ENABLE_COVERAGE)
    add_compile_options(--coverage)
    add_link_options(--coverage)
endif()

if(ENABLE_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -O1 -g)
    add_link_options(-fsanitize=address,undefined)
endif()

# ---------------------------------------------------------------------------
# Version (git describe --tags --always --dirty, ou "dev")
# ---------------------------------------------------------------------------
execute_process(
    COMMAND git describe --tags --always --dirty
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    OUTPUT_VARIABLE GEDVIEW_VERSION
    ERROR_QUIET
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(NOT GEDVIEW_VERSION)
    set(GEDVIEW_VERSION "dev")
endif()
message(STATUS "Version gedview: ${GEDVIEW_VERSION}")

# ---------------------------------------------------------------------------
# Sources du cœur (indépendant de ncurses : core, i18n, view)
# ---------------------------------------------------------------------------
file(GLOB CORE_SOURCES CONFIGURE_DEPENDS
    "src/core/*.c"
    "src/i18n/*.c"
    "src/view/*.c"
)

add_library(gedview_core STATIC ${CORE_SOURCES})
target_include_directories(gedview_core PUBLIC ${COMMON_INCLUDES})
target_compile_definitions(gedview_core PRIVATE GEDVIEW_VERSION="${GEDVIEW_VERSION}")

# ---------------------------------------------------------------------------
# Sources UI utilisables dans les tests (ne dépendent pas directement de ncurses
# au niveau du lien, même si input.c inclut <ncurses.h> pour les déclarations)
# ---------------------------------------------------------------------------
set(UI_TESTABLE_SOURCES
    src/ui/external.c
    src/ui/external_target.c
    src/ui/input.c
)

add_library(gedview_ui_testable STATIC ${UI_TESTABLE_SOURCES})
target_include_directories(gedview_ui_testable PUBLIC ${COMMON_INCLUDES})
target_link_libraries(gedview_ui_testable PUBLIC gedview_core PkgConfig::NCURSES)
target_compile_definitions(gedview_ui_testable PRIVATE GEDVIEW_VERSION="${GEDVIEW_VERSION}")

# ---------------------------------------------------------------------------
# Sources UI strictement ncurses (screen, treeview, panels, help)
# ---------------------------------------------------------------------------
set(UI_NCURSES_SOURCES
    src/ui/help.c
    src/ui/panel_citations.c
    src/ui/panel_detail.c
    src/ui/panel_filter.c
    src/ui/panel_list.c
    src/ui/screen.c
    src/ui/screen_notice.c
    src/ui/session.c
    src/ui/screen_prompt.c
    src/ui/screen_status.c
    src/ui/treeview.c
)

add_library(gedview_ui STATIC ${UI_NCURSES_SOURCES})
target_include_directories(gedview_ui PUBLIC ${COMMON_INCLUDES})
target_link_libraries(gedview_ui PUBLIC gedview_ui_testable PkgConfig::NCURSES)
target_compile_definitions(gedview_ui PRIVATE GEDVIEW_VERSION="${GEDVIEW_VERSION}")

# ---------------------------------------------------------------------------
# Executable principal
# ---------------------------------------------------------------------------
add_executable(gedview src/main.c)
target_link_libraries(gedview PRIVATE gedview_ui)

# ---------------------------------------------------------------------------
# Framework Unity (vendoré)
# ---------------------------------------------------------------------------
add_library(unity STATIC vendor/unity/unity.c)
target_include_directories(unity PUBLIC "${CMAKE_SOURCE_DIR}/vendor/unity")

# ---------------------------------------------------------------------------
# Support des tests (fixtures, unity_support) — dépend du cœur
# ---------------------------------------------------------------------------
add_library(test_support STATIC
    tests/support/fixtures.c
    tests/support/unity_support.c
)
target_include_directories(test_support PUBLIC ${COMMON_INCLUDES} "${CMAKE_SOURCE_DIR}/vendor/unity")
target_link_libraries(test_support PUBLIC gedview_core gedview_ui_testable)

# ---------------------------------------------------------------------------
# Stub ncurses (remplace les appels ncurses réels par des doubles sans terminal)
# ---------------------------------------------------------------------------
add_library(ncurses_stub STATIC tests/support/ncurses_stub.c)
target_include_directories(ncurses_stub PUBLIC
    "${CMAKE_SOURCE_DIR}/tests/support/stub_ncurses"
)

# ---------------------------------------------------------------------------
# Sources UI compilées avec le stub (pour les tests d'affichage)
# ---------------------------------------------------------------------------
set(STUB_UI_SOURCES
    src/ui/screen.c
    src/ui/screen_status.c
    src/ui/screen_prompt.c
    src/ui/screen_notice.c
    src/ui/help.c
    src/ui/panel_list.c
    src/ui/panel_detail.c
    src/ui/panel_filter.c
    src/ui/panel_citations.c
    src/ui/treeview.c
    src/ui/session.c
    src/ui/input.c
)

# Tests nécessitant le stub ncurses et les objets UI associés
set(STUB_TEST_NAMES test_treeview test_screen_notice test_screen_prompt test_screen_status test_screen_panels test_session_startup test_help test_panel_list test_panel_detail test_panel_citations test_panel_filter)

# ---------------------------------------------------------------------------
# Tests unitaires : un exécutable par fichier tests/*/test_*.c
# ---------------------------------------------------------------------------
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS "tests/*/test_*.c")

foreach(test_src ${TEST_SOURCES})
    get_filename_component(test_name ${test_src} NAME_WE)

    # Tests désactivés sur Windows (portabilité des chemins non résolue)
    if(WINDOWS AND (test_name STREQUAL "test_state" OR test_name STREQUAL "test_external" OR test_name STREQUAL "test_external_target" OR test_name STREQUAL "test_screen_status" OR test_name STREQUAL "test_nav_search"))
        continue()
    endif()

    add_executable(${test_name} ${test_src})

    # Déterminer si le test a besoin du stub ncurses
    list(FIND STUB_TEST_NAMES ${test_name} stub_idx)

    if(NOT stub_idx EQUAL -1)
        # Compiler tous les sources UI avec le stub (simplifie la maintenance)
        foreach(ui_src ${STUB_UI_SOURCES})
            target_sources(${test_name} PRIVATE ${ui_src})
        endforeach()

        target_link_libraries(${test_name} PRIVATE
            ncurses_stub
            unity
            test_support
        )
        target_include_directories(${test_name} PRIVATE
            "${CMAKE_SOURCE_DIR}/tests/support/stub_ncurses"
            BEFORE
            ${COMMON_INCLUDES}
            "${CMAKE_SOURCE_DIR}/vendor/unity"
        )
    else()
        # Tests normaux : pas de ncurses, lient test_support (qui tire gedview_core + gedview_ui_testable)
        target_link_libraries(${test_name} PRIVATE
            unity
            test_support
        )
    endif()

    # Enregistrer le test pour ctest
    add_test(NAME ${test_name} COMMAND $<TARGET_FILE:${test_name}>)
    set_tests_properties(${test_name} PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
endforeach()

# ---------------------------------------------------------------------------
# Cible agrégée pour lancer tous les tests
# ---------------------------------------------------------------------------
add_custom_target(run_tests
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
    COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
    COMMENT "Construction et exécution de tous les tests unitaires et d'intégration"
    VERBATIM
)

# ---------------------------------------------------------------------------
# Cibles qualité
# ---------------------------------------------------------------------------
find_program(CLANG_TIDY_EXE clang-tidy)
find_program(CLANG_FORMAT_EXE clang-format)
find_program(CPPCHECK_EXE cppcheck)
find_program(GCOV_EXE gcov)

# Cible check-tools : vérifie la présence des outils de build et de qualité.
add_custom_target(check-tools
    COMMAND ${CMAKE_COMMAND} -E echo "Vérification des outils de build et de qualité..."
    COMMAND gcc --version
    COMMAND gcov --version
    COMMAND cppcheck --version
    COMMAND clang-format --version
    COMMAND clang-tidy --version
    COMMAND pkg-config --exists ncursesw
    COMMAND ${CMAKE_COMMAND} -E echo "Tous les outils requis sont présents"
    COMMENT "Vérification des outils requis"
    VERBATIM
)

set(ALL_C_SOURCES ${CORE_SOURCES} ${UI_TESTABLE_SOURCES} ${UI_NCURSES_SOURCES} ${TEST_SOURCES}
    tests/support/fixtures.c tests/support/unity_support.c)

# Sources exclues de lint (même logique que le build CMake, plus test_session.c
# et test_treenav.c qui posent problème avec clang-tidy dans ce contexte CMake)
set(LINT_SOURCES ${ALL_C_SOURCES})
foreach(excl
    tests/view/test_session.c
    tests/view/test_treenav.c
)
    list(REMOVE_ITEM LINT_SOURCES "${CMAKE_SOURCE_DIR}/${excl}")
endforeach()

if(CLANG_TIDY_EXE)
    add_custom_target(lint
        COMMAND ${CLANG_TIDY_EXE}
            -p ${CMAKE_BINARY_DIR}
            --warnings-as-errors=*
            -header-filter='src/.*|include/.*'
            ${LINT_SOURCES}
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Exécution de clang-tidy"
        VERBATIM
    )
endif()

if(CPPCHECK_EXE)
    add_custom_target(cppcheck
        COMMAND ${CPPCHECK_EXE}
            --enable=warning,style,performance,portability
            --std=c11 --inline-suppr
            -DBASE_LANG="en"
            --error-exitcode=1 --quiet
            --suppress=constVariablePointer:tests/*
            --suppress=constParameterPointer:src/core/database.c
            --suppress=syntaxError:tests/*/test_*.c
            --suppress=nullPointerRedundantCheck:tests/*
            --suppress=nullPointerOutOfResources:tests/*

            ${COMMON_INCLUDES} -I${CMAKE_SOURCE_DIR}/vendor/unity
            src tests
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Exécution de cppcheck"
        VERBATIM
    )
endif()

if(CLANG_FORMAT_EXE)
    add_custom_target(format
        COMMAND ${CLANG_FORMAT_EXE} -i ${ALL_C_SOURCES}
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Formatage clang-format"
        VERBATIM
    )

    add_custom_target(format-check
        COMMAND ${CLANG_FORMAT_EXE} --dry-run --Werror ${ALL_C_SOURCES}
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Vérification du formatage clang-format"
        VERBATIM
    )
endif()

# ---------------------------------------------------------------------------
# Couverture et sanitize
# ---------------------------------------------------------------------------
if(ENABLE_COVERAGE)
    add_custom_target(coverage
        COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
        COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
        COMMAND find ${CMAKE_BINARY_DIR} -name '*.gcno' -exec gcov -n -b {} \;
        COMMENT "Génération du rapport de couverture gcov"
        VERBATIM
    )
endif()

if(ENABLE_SANITIZE)
    add_custom_target(sanitize
        COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
        COMMAND env ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ${CMAKE_CTEST_COMMAND} --test-dir ${CMAKE_BINARY_DIR} --output-on-failure
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Exécution des tests avec AddressSanitizer/UndefinedBehaviorSanitizer"
        VERBATIM
    )
endif()

# ---------------------------------------------------------------------------
# Chemins d'installation (dérivés de CMAKE_INSTALL_PREFIX, ~/.local par défaut)
# ---------------------------------------------------------------------------
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "$ENV{HOME}/.local" CACHE PATH "Installation prefix" FORCE)
endif()
get_filename_component(CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}" ABSOLUTE)

set(APPDIR "${CMAKE_INSTALL_PREFIX}/share/gedview" CACHE PATH "Répertoire d'installation de l'application")
set(BINDIR "${CMAKE_INSTALL_PREFIX}/bin" CACHE PATH "Répertoire des exécutables installés")
set(DESKTOP_DIR "${CMAKE_INSTALL_PREFIX}/share/applications" CACHE PATH "Répertoire des entrées de menu")

message(STATUS "Installation prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "App dir: ${APPDIR}")
message(STATUS "Desktop dir: ${DESKTOP_DIR}")

# ---------------------------------------------------------------------------
# Installation
# ---------------------------------------------------------------------------
install(TARGETS gedview RUNTIME DESTINATION bin COMPONENT common)
install(PROGRAMS "${CMAKE_SOURCE_DIR}/scripts/gedview-open" DESTINATION bin COMPONENT common)
install(DIRECTORY "${CMAKE_SOURCE_DIR}/lang/" DESTINATION share/gedview/lang COMPONENT common)
install(DIRECTORY "${CMAKE_SOURCE_DIR}/lang/" DESTINATION bin/lang COMPONENT common)

configure_file(${CMAKE_SOURCE_DIR}/scripts/gedview.desktop.in
    ${CMAKE_BINARY_DIR}/gedview.desktop @ONLY)
install(FILES "${CMAKE_BINARY_DIR}/gedview.desktop" DESTINATION share/applications
    COMPONENT desktop)

configure_file(${CMAKE_SOURCE_DIR}/scripts/gedview-velocitty.desktop.in
    ${CMAKE_BINARY_DIR}/gedview-velocitty.desktop @ONLY)
install(FILES "${CMAKE_BINARY_DIR}/gedview-velocitty.desktop" DESTINATION share/applications
    COMPONENT velocitty)

# Générer le script de désinstallation CMake
configure_file(${CMAKE_SOURCE_DIR}/CMakeUninstall.txt.in
    ${CMAKE_BINARY_DIR}/cmake_uninstall.cmake @ONLY)

# ---------------------------------------------------------------------------
# Cibles d'installation utilisateur (équivalents des cibles d'installation CMake)
# ---------------------------------------------------------------------------
add_custom_target(install-desktop
    COMMAND ${CMAKE_COMMAND} --build . --target gedview
    COMMAND ${CMAKE_COMMAND} --install "${CMAKE_BINARY_DIR}" --component common
    COMMAND ${CMAKE_COMMAND} --install "${CMAKE_BINARY_DIR}" --component desktop
    COMMENT "Installation gedview (entrée de menu gnome-terminal)"
    VERBATIM
)

add_custom_target(install-velocitty
    COMMAND ${CMAKE_COMMAND} --build . --target gedview
    COMMAND ${CMAKE_COMMAND} --install "${CMAKE_BINARY_DIR}" --component common
    COMMAND ${CMAKE_COMMAND} --install "${CMAKE_BINARY_DIR}" --component velocitty
    COMMENT "Installation gedview (entrée de menu velocitty)"
    VERBATIM
)

add_custom_target(uninstall-desktop
    COMMAND ${CMAKE_COMMAND} -P "${CMAKE_BINARY_DIR}/cmake_uninstall.cmake"
    COMMENT "Désinstallation gedview"
    VERBATIM
)

add_custom_target(uninstall-velocitty
    COMMAND ${CMAKE_COMMAND} -P "${CMAKE_BINARY_DIR}/cmake_uninstall.cmake"
    COMMENT "Désinstallation gedview"
    VERBATIM
)

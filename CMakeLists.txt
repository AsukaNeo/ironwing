cmake_minimum_required(VERSION 3.20)

# IronWing: GunValkyrie (Xbox, 2002), statically recompiled with xboxrecomp. The toolkit sits next to this folder
# (../xboxrecomp), and the game's code is lifted into src/recomp/gen/ by
# lift.sh from your own copy. That folder is never committed.

project(ironwing C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX)

set(XBOXRECOMP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../xboxrecomp" CACHE PATH
    "Path to the xboxrecomp toolkit (v0.19.0 plus this project's iw-v019 branch)")
add_subdirectory(${XBOXRECOMP_DIR} ${CMAKE_BINARY_DIR}/xboxrecomp)

# CONFIGURE_DEPENDS so a re-lift that adds or removes a file is picked up
# without re-running cmake by hand.
file(GLOB RECOMP_GEN_SOURCES CONFIGURE_DEPENDS "src/recomp/gen/*.c")

add_executable(${PROJECT_NAME} WIN32
    src/main.c
    src/recomp_manual.c          # hand-written replacements for game functions
    src/game_check.c             # is this the supported default.xbe?
    src/game_import.c            # first-run setup from a disc image or folder
    src/xiso.c                   # Xbox disc image reader
    src/prof_sampler.c           # sampling profiler, off unless RECOMP_PROF=1
    src/iw_controls.c            # Original / Modern control schemes, controls card
    src/iw_help.c                # the controls on screen in a mission
    ${RECOMP_GEN_SOURCES}
)
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/recomp
    ${XBOXRECOMP_DIR}/include
    # recomp_types.h, which the lifted code includes: a fresh lift
    # writes none, so a build from build.bat takes the toolkit's.
    ${XBOXRECOMP_DIR}/templates/runtime
)
target_link_libraries(${PROJECT_NAME} PRIVATE
    xboxrecomp
    d3d11 dxgi dxguid xinput winmm
    bcrypt                       # SHA-1 for the game check
    dbghelp                      # crash reports name the guest function that faulted
)
if(MSVC)
    # The generated files are huge: /bigobj for their section count.
    target_compile_options(${PROJECT_NAME} PRIVATE /bigobj /MP8)
    target_link_options(${PROJECT_NAME} PRIVATE /LARGEADDRESSAWARE /MAP)
endif()

# Window title prefix and settings file name (ironwing.ini).
target_compile_definitions(xbox_video PRIVATE RECOMP_APP_NAME="IronWing")

option(IW_RELEASE "Build for a downloadable release" OFF)
if(IW_RELEASE)
    target_compile_definitions(${PROJECT_NAME} PRIVATE IW_RELEASE=1)
else()
    file(TO_NATIVE_PATH "${XBOXRECOMP_DIR}/game_files" IW_FALLBACK_GAME_DIR_NATIVE)
    string(REPLACE "\\" "\\\\" IW_FALLBACK_GAME_DIR_C "${IW_FALLBACK_GAME_DIR_NATIVE}")
    target_compile_definitions(${PROJECT_NAME} PRIVATE
        IW_FALLBACK_GAME_DIR="${IW_FALLBACK_GAME_DIR_C}")
endif()

set(IW_VERSION "dev" CACHE STRING "Version shown on the launcher")
target_compile_definitions(${PROJECT_NAME} PRIVATE IW_VERSION="${IW_VERSION}")

# The exe's icon, the settings sidebar's logo, the title screen's wordmark and
# the menu theme, from assets/ (src/ironwing.rc.in). Absolute paths, so rc.exe
# finds them from any folder. The version in the four numbers a VERSIONINFO
# takes: "dev" is 0,0,0,0.
set(IW_ICON "${CMAKE_CURRENT_SOURCE_DIR}/assets/ironwing.ico")
set(IW_LOGO "${CMAKE_CURRENT_SOURCE_DIR}/assets/ironwing-logo.png")
set(IW_TITLE "${CMAKE_CURRENT_SOURCE_DIR}/assets/ironwing-title.png")
set(IW_TITLE_MARK "${CMAKE_CURRENT_SOURCE_DIR}/assets/asukaneo-mark.png")
set(IW_THEME "${CMAKE_CURRENT_SOURCE_DIR}/assets/ironwing-theme.txt")
set(IW_VERSION_RC "0,0,0,0")
if(IW_VERSION MATCHES "([0-9]+)\\.([0-9]+)\\.([0-9]+)")
    set(IW_VERSION_RC "${CMAKE_MATCH_1},${CMAKE_MATCH_2},${CMAKE_MATCH_3},0")
endif()
configure_file(src/ironwing.rc.in ${CMAKE_CURRENT_BINARY_DIR}/ironwing.rc @ONLY)
target_sources(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/ironwing.rc)

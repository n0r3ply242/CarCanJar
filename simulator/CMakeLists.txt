# CarCanJar PC-Simulator (Linux/macOS/Windows-MSYS2) – LVGL 9.5 + SDL2
#   cmake -B build -S simulator && cmake --build build -j
#   ./build/carcanjar_sim                 (Fenster 800x480, Maus = Touch)
#   ./build/carcanjar_sim --screenshots out/   (headless, PPM-Screenshots aller Seiten)
cmake_minimum_required(VERSION 3.16)
project(carcanjar_sim C)
set(CMAKE_C_STANDARD 11)

set(REPO ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(LV_CONF_PATH ${CMAKE_CURRENT_SOURCE_DIR}/lv_conf.h CACHE STRING "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)

find_package(PkgConfig)
if(PkgConfig_FOUND)
    pkg_check_modules(SDL2 sdl2)
endif()

add_subdirectory(${REPO}/components/lvgl ${CMAKE_BINARY_DIR}/lvgl)
if(SDL2_FOUND)
    target_compile_definitions(lvgl PUBLIC CC_SIM_SDL=1)
    target_include_directories(lvgl PUBLIC ${SDL2_INCLUDE_DIRS})
endif()
target_compile_definitions(lvgl PUBLIC LV_CONF_INCLUDE_SIMPLE=1)
target_include_directories(lvgl PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_subdirectory(${REPO}/components/cc_core ${CMAKE_BINARY_DIR}/cc_core)
add_subdirectory(${REPO}/components/cc_mercedes ${CMAKE_BINARY_DIR}/cc_mercedes)
add_subdirectory(${REPO}/components/cc_ui ${CMAKE_BINARY_DIR}/cc_ui)

add_executable(carcanjar_sim main.c cc_hal_sim.c)
target_link_libraries(carcanjar_sim cc_ui cc_core lvgl m)
if(SDL2_FOUND)
    target_link_libraries(carcanjar_sim ${SDL2_LIBRARIES})
endif()

# Host-Tests der plattformunabhängigen Logik
enable_testing()
add_executable(carcanjar_tests ${REPO}/tests/test_core.c)
target_link_libraries(carcanjar_tests cc_core)
add_test(NAME cc_core COMMAND carcanjar_tests)
add_executable(carcanjar_scan_tests ${REPO}/tests/test_mb_scan.c)
target_link_libraries(carcanjar_scan_tests cc_mercedes)
add_test(NAME mb_scan COMMAND carcanjar_scan_tests)

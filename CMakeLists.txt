cmake_minimum_required(VERSION 3.20)

project(GEOSDemo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(GEOS CONFIG REQUIRED)

add_executable(GEOSDemo main.cpp)
target_link_libraries(GEOSDemo PRIVATE GEOS::geos GEOS::geos_c)

set(GEOS_SCENARIO_DATA_DIR "${CMAKE_SOURCE_DIR}/data")

set(SCENARIO_TARGETS
    scenario_00_bootstrap
    scenario_01_inventory
    scenario_02_metrics
    scenario_03_spatial_join
    scenario_04_land_dispute
    scenario_05_delivery_zone
    scenario_06_qc_makevalid
    scenario_07_c_api
    scenario_08_handoff
    scenario_09_read_source
)

foreach(target_name IN LISTS SCENARIO_TARGETS)
    add_executable(${target_name} "examples/${target_name}.cpp")
    target_include_directories(${target_name} PRIVATE "${GEOS_SCENARIO_DATA_DIR}")
    target_link_libraries(${target_name} PRIVATE GEOS::geos GEOS::geos_c)
endforeach()
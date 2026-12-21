cmake_minimum_required(VERSION 3.20)

project(GEOSDemo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
  add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/utf-8>)
endif()

find_package(GEOS CONFIG REQUIRED)

if(WIN32)
  function(geos_copy_runtime_dlls target_name)
    if(TARGET GEOS::geos AND TARGET GEOS::geos_c)
      add_custom_command(
        TARGET ${target_name}
        POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:GEOS::geos>"
                "$<TARGET_FILE:GEOS::geos_c>"
                "$<TARGET_FILE_DIR:${target_name}>"
        COMMENT "Copy GEOS runtime DLLs next to ${target_name}"
        VERBATIM)
    endif()
  endfunction()
endif()

add_executable(GEOSDemo main.cpp)
target_link_libraries(GEOSDemo PRIVATE GEOS::geos GEOS::geos_c)
if(WIN32)
  geos_copy_runtime_dlls(GEOSDemo)
endif()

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
    if(WIN32)
        geos_copy_runtime_dlls(${target_name})
    endif()
endforeach()
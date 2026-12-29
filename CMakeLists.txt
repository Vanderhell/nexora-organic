# SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0
cmake_minimum_required(VERSION 3.16)
project(nexora-organic VERSION 0.1.0 LANGUAGES C)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(NEXORA_BUILD_TESTS "Build selected deterministic regression tests" OFF)
option(NEXORA_BUILD_EXAMPLES "Build the examples" OFF)
option(NEXORA_BUILD_BENCHMARKS "Build benchmarks (not run by default)" OFF)
option(NEXORA_BUILD_RESEARCH "Build historical experimental components and campaigns" OFF)

add_library(nexora_organic
  src/self_organizing_network.c
)
add_library(nexora::organic ALIAS nexora_organic)
add_library(son ALIAS nexora_organic)
set_target_properties(nexora_organic PROPERTIES EXPORT_NAME organic INTERFACE_NEXORA_LICENSE "LicenseRef-NEXORA-Evaluation-1.0")
target_include_directories(nexora_organic
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_compile_features(nexora_organic PUBLIC c_std_11)
if(MSVC)
  target_compile_options(nexora_organic PRIVATE /W4 /WX)
else()
  target_compile_options(nexora_organic PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

if(NEXORA_BUILD_TESTS)
  include(CTest)
  if(BUILD_TESTING)
    add_executable(nexora_organic_test_self_organizing_network tests/test_self_organizing_network.c tests/reference_simulator.c)
    target_compile_definitions(nexora_organic_test_self_organizing_network PRIVATE SON_TEST_SKIP_LONG_CAMPAIGNS)
    target_link_libraries(nexora_organic_test_self_organizing_network PRIVATE nexora_organic)
    if(MSVC)
      target_compile_options(nexora_organic_test_self_organizing_network PRIVATE /UNDEBUG /W4 /WX)
    else()
      target_compile_options(nexora_organic_test_self_organizing_network PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME nexora_organic_test_self_organizing_network COMMAND nexora_organic_test_self_organizing_network)
  endif()
endif()

if(NEXORA_BUILD_EXAMPLES)
  foreach(example minimal application_fixed_memory)
    add_executable(nexora_organic_example_${example} examples/${example}.c)
    target_link_libraries(nexora_organic_example_${example} PRIVATE nexora_organic)
  endforeach()
  if(NEXORA_BUILD_TESTS AND BUILD_TESTING)
    add_test(NAME nexora_organic_example_minimal COMMAND nexora_organic_example_minimal)
    add_test(NAME nexora_organic_example_application COMMAND nexora_organic_example_application_fixed_memory)
  endif()
endif()

if(NEXORA_BUILD_BENCHMARKS)
  add_executable(nexora_organic_benchmark bench/bench_self_organizing_network.c)
  target_link_libraries(nexora_organic_benchmark PRIVATE nexora_organic)
endif()

if(NEXORA_BUILD_RESEARCH)
  add_executable(nexora_organic_historical_core_campaign tests/test_self_organizing_network.c tests/random_campaign.c tests/reference_simulator.c)
  target_link_libraries(nexora_organic_historical_core_campaign PRIVATE nexora_organic)
  add_executable(nexora_organic_community_campaign tests/community_campaign.c)
  add_executable(nexora_organic_scientific_campaign tests/scientific_campaign.c)
  add_executable(nexora_organic_mechanism_campaign tests/mechanism_campaign.c)
  add_executable(nexora_organic_mechanism_a_phase2 tests/mechanism_a_phase2.c)
  target_link_libraries(nexora_organic_community_campaign PRIVATE nexora_organic)
  target_link_libraries(nexora_organic_scientific_campaign PRIVATE nexora_organic)
  target_link_libraries(nexora_organic_mechanism_campaign PRIVATE nexora_organic)
  target_link_libraries(nexora_organic_mechanism_a_phase2 PRIVATE nexora_organic)
endif()

install(TARGETS nexora_organic
  EXPORT NEXORAorganicTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT NEXORAorganicTargets
  FILE nexora-organicTargets.cmake
  NAMESPACE nexora::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nexora-organic
)
configure_package_config_file(
  cmake/nexora-organicConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/nexora-organicConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nexora-organic
)
write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/nexora-organicConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion
)
install(FILES
  LICENSE
  NOTICE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/${PROJECT_NAME}
)

install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/nexora-organicConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/nexora-organicConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nexora-organic
)

cmake_minimum_required(VERSION 3.16)
project(googletest_tutorial LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# GoogleTest のみ取得 (GoogleMock は使わないため BUILD_GMOCK=OFF)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.17.0
  GIT_SHALLOW    TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# ============================================================================
# 1. テスト対象 ＆ 下位モックの独立サービス実行ファイル (GoogleTest 非依存)
# ============================================================================
function(add_service_binary target_name source_file)
  add_executable(${target_name} ${source_file})
  target_include_directories(${target_name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/common)
  if(MSVC)
    target_compile_options(${target_name} PRIVATE /W4)
  else()
    target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endfunction()

add_service_binary(device_bridge_service targets/device_bridge_service.cpp)
add_service_binary(mock_driver_service   targets/mock_driver_service.cpp)

# ============================================================================
# 2. CTest + GoogleTest (外部 VTS テストランナー群)
# ============================================================================
enable_testing()
include(GoogleTest)

add_test(
  NAME vts_services_setup
  COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/scripts/service_ctl.sh start ${CMAKE_CURRENT_BINARY_DIR}
)
add_test(
  NAME vts_services_cleanup
  COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/scripts/service_ctl.sh stop ${CMAKE_CURRENT_BINARY_DIR}
)
set_tests_properties(vts_services_setup PROPERTIES FIXTURES_SETUP VtsServices)
set_tests_properties(vts_services_cleanup PROPERTIES FIXTURES_CLEANUP VtsServices)

function(add_vts_test target_name source_file)
  add_executable(${target_name} ${source_file})
  target_include_directories(${target_name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/common)
  target_link_libraries(${target_name} PRIVATE GTest::gtest_main)
  if(MSVC)
    target_compile_options(${target_name} PRIVATE /W4)
  else()
    target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
  endif()

  add_dependencies(${target_name} device_bridge_service mock_driver_service)

  gtest_discover_tests(${target_name}
    PROPERTIES
      FIXTURES_REQUIRED "VtsServices"
      RESOURCE_LOCK "VtsServicePorts"
  )
endfunction()

# 各レッスン VTS
add_vts_test(vts01_basics            tests/01_basics_vts_test.cpp)
add_vts_test(vts02_fixtures          tests/02_fixtures_vts_test.cpp)
add_vts_test(vts03_parameterized     tests/03_parameterized_vts_test.cpp)
add_vts_test(vts04_service_mock      tests/04_service_mock_vts_test.cpp)
add_vts_test(vts05_advanced          tests/05_advanced_vts_test.cpp)

# 演習問題と解答例
add_vts_test(vts_exercises           exercises/exercises_test.cpp)
add_vts_test(vts_exercises_solutions exercises/solutions/exercises_solution_test.cpp)

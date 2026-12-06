cmake_minimum_required(VERSION 3.16)
project(googletest_tutorial LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# GoogleTest を GitHub から自動取得 (FetchContent)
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
# 1. テスト対象の独立実行ファイル群 (GoogleTest に一切依存しない / ライブラリ化もしない)
# ============================================================================
function(add_target_binary target_name source_file)
  add_executable(${target_name} ${source_file})
  target_include_directories(${target_name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/common)
  if(MSVC)
    target_compile_options(${target_name} PRIVATE /W4)
  else()
    target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endfunction()

add_target_binary(calc_cli_app          targets/calc_cli_app.cpp)
add_target_binary(account_service       targets/account_service.cpp)
add_target_binary(mock_driver_service   targets/mock_driver_service.cpp)
add_target_binary(device_bridge_service targets/device_bridge_service.cpp)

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

function(add_vts_test target_name source_file needs_services)
  add_executable(${target_name} ${source_file})
  target_include_directories(${target_name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/common)
  target_link_libraries(${target_name} PRIVATE GTest::gtest_main)
  if(MSVC)
    target_compile_options(${target_name} PRIVATE /W4)
  else()
    target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
  endif()

  add_dependencies(${target_name}
    calc_cli_app
    account_service
    mock_driver_service
    device_bridge_service
  )
  target_compile_definitions(${target_name}
    PRIVATE
      CALC_CLI_BIN="$<TARGET_FILE:calc_cli_app>"
  )

  if(needs_services)
    gtest_discover_tests(${target_name}
      PROPERTIES
        FIXTURES_REQUIRED "VtsServices"
        RESOURCE_LOCK "VtsServicePorts"
    )
  else()
    gtest_discover_tests(${target_name})
  endif()
endfunction()

# 各レッスン VTS
add_vts_test(vts01_basics            tests/01_basics_vts_test.cpp        OFF)
add_vts_test(vts02_fixtures          tests/02_fixtures_vts_test.cpp      ON)
add_vts_test(vts03_parameterized     tests/03_parameterized_vts_test.cpp ON)
add_vts_test(vts04_service_mock      tests/04_service_mock_vts_test.cpp  ON)
add_vts_test(vts05_advanced          tests/05_advanced_vts_test.cpp      ON)

# 演習問題と解答例
add_vts_test(vts_exercises           exercises/exercises_test.cpp                  ON)
add_vts_test(vts_exercises_solutions exercises/solutions/exercises_solution_test.cpp ON)

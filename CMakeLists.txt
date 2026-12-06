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
# Windows (MSVC) でのランタイムライブラリ衝突を防ぐ推奨設定
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

find_package(Threads REQUIRED)

# チュートリアルでテスト対象となるサンプルコード群
add_library(tutorial_lib
  src/calculator.cpp
  src/bank_account.cpp
  src/validator.cpp
  src/order_service.cpp
  src/device_bridge.cpp
)
target_include_directories(tutorial_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(tutorial_lib PUBLIC Threads::Threads)
if(MSVC)
  target_compile_options(tutorial_lib PRIVATE /W4)
else()
  target_compile_options(tutorial_lib PRIVATE -Wall -Wextra -Wpedantic)
endif()

# 本番アプリ (GoogleTest には依存しない)
add_executable(tutorial_app app/main.cpp)
target_link_libraries(tutorial_app PRIVATE tutorial_lib)
if(MSVC)
  target_compile_options(tutorial_app PRIVATE /W4)
else()
  target_compile_options(tutorial_app PRIVATE -Wall -Wextra -Wpedantic)
endif()

# CTest と GoogleTest の連携を有効化
enable_testing()
include(GoogleTest)

# テストターゲットを簡潔に定義するためのヘルパー関数
function(add_tutorial_test target_name source_file)
  add_executable(${target_name} ${source_file})
  target_link_libraries(${target_name}
    PRIVATE
      tutorial_lib
      GTest::gmock_main
  )
  if(MSVC)
    target_compile_options(${target_name} PRIVATE /W4)
  else()
    target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
  gtest_discover_tests(${target_name})
endfunction()

# 各レッスンのテスト
add_tutorial_test(lesson01_basics                  tests/01_basics_test.cpp)
add_tutorial_test(lesson02_fixtures                tests/02_fixtures_test.cpp)
add_tutorial_test(lesson03_parameterized_and_typed tests/03_parameterized_and_typed_test.cpp)
add_tutorial_test(lesson04_mocking_gmock           tests/04_mocking_gmock_test.cpp)
add_tutorial_test(lesson05_advanced_techniques     tests/05_advanced_techniques_test.cpp)
add_tutorial_test(lesson07_socket_driver           tests/07_socket_driver_test.cpp)

# Lesson 8: サービス連携 (mock_driver_app / target_app_proc を常駐起動 + lesson08_vts_runner)
add_executable(mock_driver_app multiprocess/mock_driver_app.cpp)
add_executable(target_app_proc multiprocess/target_app_proc.cpp)
if(NOT MSVC)
  target_compile_options(mock_driver_app PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_options(target_app_proc PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(lesson08_vts_runner tests/08_multiprocess_vts_test.cpp)
target_include_directories(lesson08_vts_runner PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/multiprocess)
target_link_libraries(lesson08_vts_runner PRIVATE tutorial_lib GTest::gmock_main)
if(MSVC)
  target_compile_options(lesson08_vts_runner PRIVATE /W4)
else()
  target_compile_options(lesson08_vts_runner PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_dependencies(lesson08_vts_runner mock_driver_app target_app_proc)

# CTest 実行時は事前にサービスを起動し、テスト完了後に停止する
add_test(
  NAME vts_services_setup
  COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/multiprocess/service_ctl.sh start ${CMAKE_CURRENT_BINARY_DIR}
)
add_test(
  NAME vts_services_cleanup
  COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/multiprocess/service_ctl.sh stop ${CMAKE_CURRENT_BINARY_DIR}
)
set_tests_properties(vts_services_setup PROPERTIES FIXTURES_SETUP VtsServices)
set_tests_properties(vts_services_cleanup PROPERTIES FIXTURES_CLEANUP VtsServices)

gtest_discover_tests(lesson08_vts_runner
  PROPERTIES
    FIXTURES_REQUIRED "VtsServices"
    RESOURCE_LOCK "VtsServicePorts"
)

# 演習問題と解答例
add_tutorial_test(exercises                        exercises/exercises_test.cpp)
add_tutorial_test(exercises_solutions              exercises/solutions/exercises_solution_test.cpp)

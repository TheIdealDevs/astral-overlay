cmake_minimum_required(VERSION 3.20)
project(astral-overlay VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# Every .cpp in src/ is compiled automatically. CONFIGURE_DEPENDS makes the
# build re-scan src/ when you add or remove files, so no CMake edits needed.
file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
)

# main.cpp is kept out of the library so the tests (which have their own
# main) can link everything else.
set(MAIN_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp)
list(REMOVE_ITEM PROJECT_SOURCES ${MAIN_SOURCE})

# --- Core library: all of src/ except main.cpp ------------------------------
add_library(${PROJECT_NAME}_core STATIC ${PROJECT_SOURCES})

target_include_directories(${PROJECT_NAME}_core PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# PUBLIC so the executable and the tests inherit the same flags.
target_compile_options(${PROJECT_NAME}_core PUBLIC
  -Wall -Wextra -Wpedantic -Wshadow -Wconversion
  $<$<CONFIG:Debug>:-g -O0 -fsanitize=address,undefined -fno-omit-frame-pointer>
)
target_link_options(${PROJECT_NAME}_core PUBLIC
  $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)

# --- Executable --------------------------------------------------------------
add_executable(${PROJECT_NAME} ${MAIN_SOURCE})
target_link_libraries(${PROJECT_NAME} PRIVATE ${PROJECT_NAME}_core)

# --- Tests: every .cpp in tests/ ---------------------------------------------
include(CTest)
if(BUILD_TESTING)
  file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp
  )
  add_executable(astral_tests ${TEST_SOURCES})
  target_link_libraries(astral_tests PRIVATE ${PROJECT_NAME}_core)
  add_test(NAME astral_tests COMMAND astral_tests)
endif()
cmake_minimum_required(VERSION 3.20)
project(astral-overlay VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# --- Core library -----------------------------------------------------------
add_library(${PROJECT_NAME}_core STATIC
  src/discovery.cpp
  src/i2c_device.cpp
  src/it8915.cpp
  src/monitor.cpp
)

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
add_executable(${PROJECT_NAME}-cli src/main.cpp)
target_link_libraries(${PROJECT_NAME}-cli PRIVATE ${PROJECT_NAME}_core)

# --- Tests: every .cpp in tests/ ---------------------------------------------
include(CTest)
if(BUILD_TESTING)
  add_executable(astral_tests tests/test_main.cpp)
  target_link_libraries(astral_tests PRIVATE ${PROJECT_NAME}_core)
  add_test(NAME astral_tests COMMAND astral_tests)
endif()

# --- Qt Widgets frontend -----------------------------------------------------
option(ASTRAL_BUILD_GUI "Build the Astral Overlay GUI" ON)
if(ASTRAL_BUILD_GUI)
  find_package(Qt6 REQUIRED COMPONENTS Widgets)

  add_executable(${PROJECT_NAME}
    src/frontend/linux_qt/main.cpp
    src/frontend/linux_qt/main_window.cpp
    src/frontend/linux_qt/main_window.hpp
    src/frontend/linux_qt/resources.qrc
  )
  set_target_properties(${PROJECT_NAME} PROPERTIES AUTOMOC ON AUTORCC ON)
  target_link_libraries(${PROJECT_NAME} PRIVATE ${PROJECT_NAME}_core Qt6::Widgets)
endif()

# --- Monitor daemon ----------------------------------------------------------
option(ASTRAL_BUILD_MONITOR "Build the background imbalance monitor daemon" ON)
if(ASTRAL_BUILD_MONITOR)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(LIBSYSTEMD REQUIRED IMPORTED_TARGET libsystemd)

  add_executable(${PROJECT_NAME}-monitor
    src/frontend/linux_monitor/main.cpp
    src/frontend/linux_monitor/notifier.cpp
    src/frontend/linux_monitor/notifier.hpp
  )
  target_link_libraries(${PROJECT_NAME}-monitor
    PRIVATE ${PROJECT_NAME}_core PkgConfig::LIBSYSTEMD
  )
endif()

# --- Install -----------------------------------------------------------------
include(GNUInstallDirs)

set(ASTRAL_SYSTEMD_USER_UNIT_DIR share/systemd/user CACHE STRING
  "Install directory for the systemd user unit, relative to CMAKE_INSTALL_PREFIX")
set(ASTRAL_UDEV_RULES_DIR lib/udev/rules.d CACHE STRING
  "Install directory for the udev rules, relative to CMAKE_INSTALL_PREFIX")

install(TARGETS ${PROJECT_NAME}-cli RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if(ASTRAL_BUILD_GUI)
  configure_file(data/astral-overlay.desktop.in
    ${CMAKE_CURRENT_BINARY_DIR}/astral-overlay.desktop @ONLY)

  install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
  install(FILES ${CMAKE_CURRENT_BINARY_DIR}/astral-overlay.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
  install(FILES data/astral-overlay.png
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/400x400/apps)
endif()

if(ASTRAL_BUILD_MONITOR)
  install(TARGETS ${PROJECT_NAME}-monitor RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
  install(FILES systemd/astral-overlay-monitor.service
    DESTINATION ${ASTRAL_SYSTEMD_USER_UNIT_DIR})
  install(FILES udev/99-astral-overlay-i2c.rules DESTINATION ${ASTRAL_UDEV_RULES_DIR})
endif()
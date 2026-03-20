cmake_minimum_required(VERSION 3.16)

include("${CMAKE_CURRENT_SOURCE_DIR}/buildaux/cmake/common/bootstrap.cmake" OPTIONAL RESULT_VARIABLE BUILD_BOOTSTRA)

project(schillo VERSION 1.0.0)
set(PLUGIN_AUTHOR "Schillo Project")
set(MACOS_BUNDLEID "app.schillo.obs-plugin")
set(LINUX_MAINTAINER_EMAIL "contact@schillo.app")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_C_STANDARD 11)

# ── Dependencies ──────────────────────────────────────────────────────────────
find_package(libobs REQUIRED)
find_package(obs-frontend-api REQUIRED)

set(ENABLE_QT ON CACHE BOOL "Enable Qt6 support")
if(ENABLE_QT)
  find_qt(COMPONENTS Core Widgets Network)
endif()

# ── Sources ───────────────────────────────────────────────────────────────────
add_library(${CMAKE_PROJECT_NAME} MODULE)

target_sources(${CMAKE_PROJECT_NAME} PRIVATE
  src/schillo-plugin.c
  src/schillo-bible.cpp
  src/schillo-server.cpp
  src/schillo-ui.cpp
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE src)

target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE
  OBS::libobs
  OBS::obs-frontend-api
)

if(ENABLE_QT)
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE
    Qt::Core Qt::Widgets Qt::Network
  )
  set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES
    AUTOMOC ON AUTOUIC ON AUTORCC ON
  )
endif()

# ── Data files (overlay + bible_data bundled) ─────────────────────────────────
set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES FOLDER "plugins")

# Install overlay + bible_data as plugin data
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/overlay/"
  DESTINATION "data/obs-plugins/${CMAKE_PROJECT_NAME}/overlay"
)
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bible_data/"
  DESTINATION "data/obs-plugins/${CMAKE_PROJECT_NAME}/bible_data"
)
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/data/"
  DESTINATION "data/obs-plugins/${CMAKE_PROJECT_NAME}"
)

# ── OBS plugin setup macro ────────────────────────────────────────────────────
# This handles OS-specific install locations (Windows/macOS/Linux)
setup_plugin_target(${CMAKE_PROJECT_NAME})

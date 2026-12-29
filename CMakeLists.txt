cmake_minimum_required(VERSION 3.21)

# Geode requiere C++23
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(WaveSpamBuffer VERSION 0.1.0)

# Todo el codigo fuente vive en src/
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_library(${PROJECT_NAME} SHARED ${SOURCES})

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "No se encuentra Geode SDK: define la variable de entorno GEODE_SDK")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

# Enlaza Geode y empaqueta el archivo .geode
setup_geode_mod(${PROJECT_NAME})

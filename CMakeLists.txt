cmake_minimum_required(VERSION 3.16)
project(noaa_station LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# ---------------------------------------------------------------------------
# Opciones del proyecto
# ---------------------------------------------------------------------------
option(ENABLE_RTLSDR "Compilar con soporte real de RTL-SDR (requiere librtlsdr)" OFF)

# ---------------------------------------------------------------------------
# Dependencias externas via FetchContent (se descargan solas, no hay que
# instalar nada manualmente salvo librtlsdr/libusb cuando actives ENABLE_RTLSDR)
# ---------------------------------------------------------------------------
include(FetchContent)

FetchContent_Declare(
  glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG        3.4
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
# WSL2/WSLg y la mayoria de distros de escritorio soportan X11 sin problema;
# desactivamos Wayland para no depender de wayland-scanner en la maquina de build.
set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

FetchContent_Declare(
  imgui
  GIT_REPOSITORY https://github.com/ocornut/imgui.git
  GIT_TAG        v1.90.9
)
FetchContent_MakeAvailable(imgui)

# ImGui no trae su propio CMakeLists usable directo: armamos una lib nosotros
add_library(imgui STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/imgui_demo.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC
  ${imgui_SOURCE_DIR}
  ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(imgui PUBLIC glfw)

find_package(OpenGL REQUIRED)

# ---------------------------------------------------------------------------
# Fuente propia del proyecto
# ---------------------------------------------------------------------------
file(GLOB_RECURSE PROJECT_C_SOURCES   ${CMAKE_SOURCE_DIR}/src/*.c)
file(GLOB_RECURSE PROJECT_CXX_SOURCES ${CMAKE_SOURCE_DIR}/src/*.cpp)

add_executable(noaa_station
  ${PROJECT_C_SOURCES}
  ${PROJECT_CXX_SOURCES}
)

target_include_directories(noaa_station PRIVATE
  ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(noaa_station PRIVATE
  imgui
  glfw
  OpenGL::GL
)

if(ENABLE_RTLSDR)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(RTLSDR REQUIRED librtlsdr)
  target_compile_definitions(noaa_station PRIVATE USE_RTLSDR=1)
  target_include_directories(noaa_station PRIVATE ${RTLSDR_INCLUDE_DIRS})
  target_link_libraries(noaa_station PRIVATE ${RTLSDR_LIBRARIES})
endif()

message(STATUS "===============================================")
message(STATUS " noaa_station - configuracion")
message(STATUS "  ENABLE_RTLSDR : ${ENABLE_RTLSDR}")
message(STATUS "  BUILD_TYPE    : ${CMAKE_BUILD_TYPE}")
message(STATUS "===============================================")

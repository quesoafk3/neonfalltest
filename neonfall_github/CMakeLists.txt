cmake_minimum_required(VERSION 3.5)
project(neonfall CXX)
set(CMAKE_CXX_STANDARD 14)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)

add_executable(neonfall src/main.cpp)
target_include_directories(neonfall PRIVATE ${SDL2_INCLUDE_DIRS})

if(COMMAND add_pkg)   # toolchain OpenOrbis de PacBrew
  target_compile_definitions(neonfall PRIVATE NF_PS4)
  target_link_libraries(neonfall ${SDL2_STATIC_LIBRARIES})
  add_self(neonfall)
  add_pkg(neonfall ${CMAKE_SOURCE_DIR}/data "NEON00001" "NEON FALL Prueba" "01.00")
else()                # PC
  target_link_libraries(neonfall ${SDL2_LIBRARIES})
endif()

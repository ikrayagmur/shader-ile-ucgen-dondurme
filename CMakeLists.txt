cmake_minimum_required(VERSION 3.10)
project(ders5_es2 C)
set(CMAKE_C_STANDARD 99)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GLFW3 REQUIRED glfw3)

add_executable(ders5 ders5.c)
target_include_directories(ders5 PRIVATE ${GLFW3_INCLUDE_DIRS})
target_link_libraries(ders5 PRIVATE ${GLFW3_LIBRARIES} GLESv2 dl pthread m)

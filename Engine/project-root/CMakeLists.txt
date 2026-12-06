cmake_minimum_required(VERSION 3.21)
project(Engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ENGINE_SCRIPT_LUA "Build with Lua scripting" ON)
option(ENGINE_SCRIPT_V8  "Build with JavaScript (V8) scripting" OFF)

add_subdirectory(core)
add_subdirectory(modules)
add_subdirectory(apps/viewer)
add_subdirectory(apps/test_flight)
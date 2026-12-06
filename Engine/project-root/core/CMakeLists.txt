# Core layer: platform + shared headers (tight internal coupling; minimal deps).
set(ENGINE_INCLUDE_DIRS ${CMAKE_SOURCE_DIR}/core ${CMAKE_SOURCE_DIR}/modules)

add_library(engine_core INTERFACE)
target_include_directories(engine_core INTERFACE ${ENGINE_INCLUDE_DIRS})

add_library(engine_platform STATIC engine/platform/Window.cpp)
target_include_directories(engine_platform PUBLIC ${ENGINE_INCLUDE_DIRS})
target_link_libraries(engine_platform PUBLIC engine_core)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
target_link_libraries(engine_platform PUBLIC glfw glm::glm)
# Pluggable modules: optional at link time; intentional edges preserved (assets→blueprint, render→assets, editor→render).
set(ENGINE_INCLUDE_DIRS ${CMAKE_SOURCE_DIR}/core ${CMAKE_SOURCE_DIR}/modules)

add_library(engine_blueprint STATIC engine/blueprint/VehicleBlueprint.cpp)
target_include_directories(engine_blueprint PUBLIC ${ENGINE_INCLUDE_DIRS})
find_package(glm CONFIG REQUIRED)
target_link_libraries(engine_blueprint PUBLIC glm::glm)

add_library(engine_assets STATIC
    engine/assets/gltf/cgltf_impl.cpp
    engine/assets/gltf/GltfStaticMesh.cpp
    engine/assets/gltf/GltfBlueprintLoader.cpp
)
target_include_directories(engine_assets PUBLIC
    ${ENGINE_INCLUDE_DIRS}
    "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/include"
)
target_link_libraries(engine_assets PUBLIC glm::glm engine_blueprint)

include(FetchContent)
set(JOLT_TARGETS OFF CACHE BOOL "" FORCE)
set(TARGET_UNIT_TESTS OFF CACHE BOOL "" FORCE)
set(TARGET_HELLO_WORLD OFF CACHE BOOL "" FORCE)
set(TARGET_PERFORMANCE_TEST OFF CACHE BOOL "" FORCE)
set(TARGET_SAMPLES OFF CACHE BOOL "" FORCE)
set(TARGET_VIEWER OFF CACHE BOOL "" FORCE)
set(DOUBLE_PRECISION ON CACHE BOOL "" FORCE)
set(USE_STATIC_MSVC_RUNTIME_LIBRARY OFF CACHE BOOL "" FORCE)
set(CROSS_PLATFORM_DETERMINISTIC OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    JoltPhysics
    GIT_REPOSITORY https://github.com/jrouwe/JoltPhysics.git
    GIT_TAG v5.7.0
)
FetchContent_GetProperties(JoltPhysics)
if(NOT joltphysics_POPULATED)
    FetchContent_Populate(JoltPhysics)
    add_subdirectory(${joltphysics_SOURCE_DIR}/Build ${joltphysics_BINARY_DIR}/jolt-build EXCLUDE_FROM_ALL)
endif()

add_library(engine_physics STATIC engine/physics/PhysicsJolt.cpp)
target_include_directories(engine_physics PUBLIC ${ENGINE_INCLUDE_DIRS})
target_compile_definitions(engine_physics PRIVATE JPH_DOUBLE_PRECISION)
target_link_libraries(engine_physics PUBLIC engine_blueprint Jolt)

add_library(engine_render STATIC
    engine/render/MeshRenderer.cpp
    engine/render/Texture2D.cpp
)
target_include_directories(engine_render PUBLIC ${ENGINE_INCLUDE_DIRS})
find_package(bgfx CONFIG REQUIRED)
target_link_libraries(engine_render PUBLIC bgfx::bgfx bgfx::bx bgfx::bimg bgfx::bimg_decode engine_assets)

add_library(engine_editor STATIC
    engine/editor/EditorViewportCamera.cpp
    engine/editor/EditorModule.cpp
    engine/editor/TransformGizmo.cpp
    engine/editor/ViewerToolbar.cpp
    engine/editor/EditorSceneGrid.cpp
    engine/editor/ViewportRay.cpp
)
target_include_directories(engine_editor PUBLIC ${ENGINE_INCLUDE_DIRS})
target_link_libraries(engine_editor PUBLIC engine_platform engine_render glm::glm)
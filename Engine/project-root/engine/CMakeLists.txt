add_library(engine_blueprint STATIC
    blueprint/VehicleBlueprint.cpp
)
target_include_directories(engine_blueprint PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
find_package(glm CONFIG REQUIRED)
target_link_libraries(engine_blueprint PUBLIC glm::glm)

add_library(engine_assets STATIC
    assets/gltf/cgltf_impl.cpp
    assets/gltf/GltfStaticMesh.cpp
    assets/gltf/GltfBlueprintLoader.cpp
)
target_include_directories(engine_assets PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/include"
)
find_package(glm CONFIG REQUIRED)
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

add_library(engine_physics STATIC physics/PhysicsJolt.cpp)
target_include_directories(engine_physics PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_compile_definitions(engine_physics PRIVATE JPH_DOUBLE_PRECISION)
target_link_libraries(engine_physics PUBLIC engine_blueprint Jolt)

add_library(engine_platform STATIC platform/Window.cpp)
target_include_directories(engine_platform PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
find_package(glfw3 CONFIG REQUIRED)
target_link_libraries(engine_platform PUBLIC glfw glm::glm)

add_library(engine_editor STATIC
    editor/EditorViewportCamera.cpp
    editor/EditorModule.cpp
    editor/TransformGizmo.cpp
    editor/ViewerToolbar.cpp
    editor/EditorSceneGrid.cpp
    editor/ViewportRay.cpp
)
target_include_directories(engine_editor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(engine_editor PUBLIC engine_platform engine_render glm::glm)

add_library(engine_render STATIC
    render/MeshRenderer.cpp
    render/Texture2D.cpp
)
target_include_directories(engine_render PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
find_package(bgfx CONFIG REQUIRED)
target_link_libraries(engine_render PUBLIC bgfx::bgfx bgfx::bx bgfx::bimg bgfx::bimg_decode engine_assets)
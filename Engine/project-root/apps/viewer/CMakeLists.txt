set(SHADER_DIR ${CMAKE_SOURCE_DIR}/modules/engine/render/shaders)
set(SHADER_OUT_DIR ${CMAKE_BINARY_DIR}/shaders/bin)

find_program(SHADERC NAMES shaderc shaderc.exe
    PATHS
        "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/tools/bgfx"
        "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/bin"
    NO_DEFAULT_PATH
)

if(NOT SHADERC)
    find_program(SHADERC NAMES shaderc)
endif()

set(BGFX_SHADER_INCLUDE "")
set(_bgfx_shader_try "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/include/bgfx")
if(EXISTS "${_bgfx_shader_try}/bgfx_shader.sh")
    set(BGFX_SHADER_INCLUDE "${_bgfx_shader_try}")
endif()

if(SHADERC AND BGFX_SHADER_INCLUDE)
    file(MAKE_DIRECTORY ${SHADER_OUT_DIR})
    set(VS_SHADER ${SHADER_OUT_DIR}/vs_mesh.dx11.bin)
    set(FS_SHADER ${SHADER_OUT_DIR}/fs_mesh.dx11.bin)
    set(VS_COLOR ${SHADER_OUT_DIR}/vs_color.dx11.bin)
    set(FS_COLOR ${SHADER_OUT_DIR}/fs_color.dx11.bin)
    set(FS_WIRE ${SHADER_OUT_DIR}/fs_wire.dx11.bin)
    set(VS_IMGUI ${SHADER_OUT_DIR}/vs_imgui.dx11.bin)
    set(FS_IMGUI ${SHADER_OUT_DIR}/fs_imgui.dx11.bin)

    add_custom_command(
        OUTPUT ${VS_SHADER}
        COMMAND ${SHADERC}
            -f ${SHADER_DIR}/vs_mesh.sc
            -o ${VS_SHADER}
            --type vertex
            --platform windows
            -p s_5_0
            -i ${BGFX_SHADER_INCLUDE}
            -i "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/include/bx/include"
            --varyingdef ${SHADER_DIR}/varying.def.sc
        DEPENDS ${SHADER_DIR}/vs_mesh.sc ${SHADER_DIR}/varying.def.sc
        COMMENT "Compiling vs_mesh.dx11.bin"
    )

    add_custom_command(
        OUTPUT ${FS_SHADER}
        COMMAND ${SHADERC}
            -f ${SHADER_DIR}/fs_mesh.sc
            -o ${FS_SHADER}
            --type fragment
            --platform windows
            -p s_5_0
            -i ${BGFX_SHADER_INCLUDE}
            --varyingdef ${SHADER_DIR}/varying.def.sc
        DEPENDS ${SHADER_DIR}/fs_mesh.sc ${SHADER_DIR}/varying.def.sc
        COMMENT "Compiling fs_mesh.dx11.bin"
    )

    add_custom_command(
        OUTPUT ${VS_COLOR}
        COMMAND ${SHADERC}
            -f ${SHADER_DIR}/vs_color.sc
            -o ${VS_COLOR}
            --type vertex
            --platform windows
            -p s_5_0
            -i ${BGFX_SHADER_INCLUDE}
            -i "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/include/bx/include"
            --varyingdef ${SHADER_DIR}/varying_color.def.sc
        DEPENDS ${SHADER_DIR}/vs_color.sc ${SHADER_DIR}/varying_color.def.sc
        COMMENT "Compiling vs_color.dx11.bin"
    )

    add_custom_command(
        OUTPUT ${FS_COLOR}
        COMMAND ${SHADERC}
            -f ${SHADER_DIR}/fs_color.sc
            -o ${FS_COLOR}
            --type fragment
            --platform windows
            -p s_5_0
            -i ${BGFX_SHADER_INCLUDE}
            --varyingdef ${SHADER_DIR}/varying_color.def.sc
        DEPENDS ${SHADER_DIR}/fs_color.sc ${SHADER_DIR}/varying_color.def.sc
        COMMENT "Compiling fs_color.dx11.bin"
    )

    add_custom_command(
        OUTPUT ${FS_WIRE}
        COMMAND ${SHADERC}
            -f ${SHADER_DIR}/fs_wire.sc
            -o ${FS_WIRE}
            --type fragment
            --platform windows
            -p s_5_0
            -i ${BGFX_SHADER_INCLUDE}
            --varyingdef ${SHADER_DIR}/varying.def.sc
        DEPENDS ${SHADER_DIR}/fs_wire.sc ${SHADER_DIR}/varying.def.sc
        COMMENT "Compiling fs_wire.dx11.bin"
    )

    add_custom_command(
        OUTPUT ${VS_IMGUI}
        COMMAND ${SHADERC}
            -f ${SHADER_DIR}/vs_imgui.sc
            -o ${VS_IMGUI}
            --type vertex
            --platform windows
            -p s_5_0
            -i ${BGFX_SHADER_INCLUDE}
            -i "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/include/bx/include"
            --varyingdef ${SHADER_DIR}/varying_imgui.def.sc
        DEPENDS ${SHADER_DIR}/vs_imgui.sc ${SHADER_DIR}/varying_imgui.def.sc
        COMMENT "Compiling vs_imgui.dx11.bin"
    )

    add_custom_command(
        OUTPUT ${FS_IMGUI}
        COMMAND ${SHADERC}
            -f ${SHADER_DIR}/fs_imgui.sc
            -o ${FS_IMGUI}
            --type fragment
            --platform windows
            -p s_5_0
            -i ${BGFX_SHADER_INCLUDE}
            --varyingdef ${SHADER_DIR}/varying_imgui.def.sc
        DEPENDS ${SHADER_DIR}/fs_imgui.sc ${SHADER_DIR}/varying_imgui.def.sc
        COMMENT "Compiling fs_imgui.dx11.bin"
    )

    add_custom_target(engine_shaders DEPENDS ${VS_SHADER} ${FS_SHADER} ${VS_COLOR} ${FS_COLOR} ${FS_WIRE} ${VS_IMGUI} ${FS_IMGUI})
else()
    message(WARNING "shaderc or bgfx shader includes not found; place prebuilt bins in ${SHADER_OUT_DIR}")
endif()

find_package(glm CONFIG REQUIRED)

add_executable(engine_viewer main.cpp)
target_include_directories(engine_viewer PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(engine_viewer PRIVATE engine_editor engine_platform engine_render engine_assets glm::glm)

if(TARGET engine_shaders)
    add_dependencies(engine_viewer engine_shaders)
endif()

if(EXISTS "${SHADER_OUT_DIR}" OR TARGET engine_shaders)
    add_custom_command(TARGET engine_viewer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:engine_viewer>/shaders/bin"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${SHADER_OUT_DIR}"
            "$<TARGET_FILE_DIR:engine_viewer>/shaders/bin"
        COMMENT "Copying shader binaries next to engine_viewer"
    )
endif()

set(CHARACTER_GLB "${CMAKE_SOURCE_DIR}/content/runtime/characters/SKM_BASP_SandboxCharacter.glb")
set(CHARACTER_BASECOLOR "${CMAKE_SOURCE_DIR}/content/runtime/characters/T_BASP_SandboxCharacter_BaseColor.png")
if(EXISTS "${CHARACTER_GLB}")
    add_custom_command(TARGET engine_viewer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:engine_viewer>/content/runtime/characters"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CHARACTER_GLB}"
            "$<TARGET_FILE_DIR:engine_viewer>/content/runtime/characters"
        COMMENT "Copying default GLB next to engine_viewer"
    )
endif()
if(EXISTS "${CHARACTER_BASECOLOR}")
    add_custom_command(TARGET engine_viewer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:engine_viewer>/content/runtime/characters"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CHARACTER_BASECOLOR}"
            "$<TARGET_FILE_DIR:engine_viewer>/content/runtime/characters"
        COMMENT "Copying character base color texture next to engine_viewer"
    )
endif()
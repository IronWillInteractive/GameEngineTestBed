add_executable(test_flight main.cpp)
target_include_directories(test_flight PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(test_flight PRIVATE engine_physics engine_assets engine_blueprint)

set(TEST_GLTF "${CMAKE_SOURCE_DIR}/content/runtime/vehicles/test_thruster.gltf")
set(TEST_BIN "${CMAKE_SOURCE_DIR}/content/runtime/vehicles/test_thruster.bin")
if(EXISTS "${TEST_GLTF}")
    add_custom_command(TARGET test_flight POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:test_flight>/content/runtime/vehicles"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${TEST_GLTF}" "$<TARGET_FILE_DIR:test_flight>/content/runtime/vehicles"
        COMMENT "Copy test_thruster.gltf next to test_flight")
endif()
if(EXISTS "${TEST_BIN}")
    add_custom_command(TARGET test_flight POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${TEST_BIN}" "$<TARGET_FILE_DIR:test_flight>/content/runtime/vehicles"
        COMMENT "Copy test_thruster.bin next to test_flight")
endif()
function(mcp_test_tools target)
    foreach(tool IN LISTS ARGN)
        list(APPEND sources "${CMAKE_SOURCE_DIR}/mcp/tools/${tool}.cpp")
    endforeach()
    target_sources(${target} PRIVATE ${sources})
    target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/qmlui)
    target_include_directories(${target} SYSTEM PRIVATE
        "$<TARGET_PROPERTY:fastmcpp_core,INTERFACE_INCLUDE_DIRECTORIES>"
    )
    target_link_libraries(${target} PRIVATE fastmcpp_core qlcplusengine)
    if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(${target} PRIVATE -O0)
    endif()
endfunction()

add_executable(mcp_idempotency_test WIN32
    idempotency_test.cpp idempotency_test.h
)

add_executable(mcp_server_security_test WIN32
    mcp_server_security_test.cpp mcp_server_security_test.h
    mcp_server_security_stubs.cpp
    ${CMAKE_SOURCE_DIR}/mcp/mcpserver.cpp
    ${CMAKE_SOURCE_DIR}/mcp/mcpserver.h
)

target_include_directories(mcp_server_security_test PRIVATE
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)
target_include_directories(mcp_server_security_test SYSTEM PRIVATE
    "$<TARGET_PROPERTY:fastmcpp_core,INTERFACE_INCLUDE_DIRECTORIES>"
)

target_link_libraries(mcp_server_security_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Network
    Qt${QT_MAJOR_VERSION}::Test
    fastmcpp_core
    qlcplusengine
    nlohmann_json::nlohmann_json
)

add_test(NAME mcp_server_security_test COMMAND mcp_server_security_test)
set_tests_properties(mcp_server_security_test PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

target_include_directories(mcp_idempotency_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_idempotency_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Test
    qlcplusengine
)

# VC Validation tests — exercises VCType, VCFields, VCValidate from vc_tools_common.h
add_executable(mcp_vc_validation_test WIN32
    vc_validation_test.cpp vc_validation_test.h
)

target_include_directories(mcp_vc_validation_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_vc_validation_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Test
    qlcplusengine
    nlohmann_json::nlohmann_json
)

# VC public tool surface tests — registered schemas and stateful behavior
add_executable(mcp_vc_tool_surface_test WIN32
    vc_tool_surface_test.cpp vc_tool_surface_test.h
    ${CMAKE_SOURCE_DIR}/qmlui/virtualconsole/gridlayout.cpp
)

target_include_directories(mcp_vc_tool_surface_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
    ${CMAKE_SOURCE_DIR}/qmlui/virtualconsole
)

target_link_libraries(mcp_vc_tool_surface_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::Test
    nlohmann_json::nlohmann_json
)
mcp_test_tools(mcp_vc_tool_surface_test
    query_tools vc_create_tools vc_update_tools vc_input_tools vc_layout_tools
)

# VC Bridge Structs tests — exercises VCBridge config structs and defaults
add_executable(mcp_vc_structs_test WIN32
    vc_bridge_structs_test.cpp vc_bridge_structs_test.h
)

target_include_directories(mcp_vc_structs_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_vc_structs_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Test
    qlcplusengine
)

# Palette Integration tests — exercises palette CRUD, scene-palette refs, functionToJson with palettes
add_executable(mcp_palette_integration_test WIN32
    palette_integration_test.cpp palette_integration_test.h
)

target_include_directories(mcp_palette_integration_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_palette_integration_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Test
    qlcplusengine
    nlohmann_json::nlohmann_json
)

# Script Tool tests — exercises JavaScript-only create_scripts MCP tool
add_executable(mcp_script_tool_test WIN32
    script_tool_test.cpp script_tool_test.h
    functionmanager_stub.cpp
)

target_include_directories(mcp_script_tool_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_script_tool_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Test
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Widgets
    qlcplusengine
    nlohmann_json::nlohmann_json
)
mcp_test_tools(mcp_script_tool_test function_tools)

# RGB Transform tests — exercises RGBMatrix::applyTransforms rotation and mirroring
add_executable(mcp_rgb_transform_test WIN32
    rgb_transform_test.cpp rgb_transform_test.h
)

target_include_directories(mcp_rgb_transform_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_rgb_transform_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Test
    qlcplusengine
)

# VC Query Filter tests — exercises vc_query_pages filtering, validation, serialization
add_executable(mcp_vc_query_filter_test WIN32
    vc_query_filter_test.cpp vc_query_filter_test.h
)

target_include_directories(mcp_vc_query_filter_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_vc_query_filter_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Test
    qlcplusengine
    nlohmann_json::nlohmann_json
)

# Query Tool tests — exercises registered query tools and their validation
add_executable(mcp_query_tools_test WIN32
    query_tools_test.cpp query_tools_test.h
)

target_include_directories(mcp_query_tools_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_query_tools_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::Test
    nlohmann_json::nlohmann_json
)
mcp_test_tools(mcp_query_tools_test query_tools channel_tools palette_tools)

# VC authoring query tools tests — queryAuthoring setup and recording tool surface
add_executable(mcp_vc_authoring_query_tools_test WIN32
    vc_authoring_query_tools_test.cpp vc_authoring_query_tools_test.h
)

target_include_directories(mcp_vc_authoring_query_tools_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_vc_authoring_query_tools_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::Test
    nlohmann_json::nlohmann_json
)
mcp_test_tools(mcp_vc_authoring_query_tools_test query_tools)

# VC authoring input tools tests — typed controls and binding authoring tool surface
add_executable(mcp_vc_authoring_input_tools_test WIN32
    vc_authoring_input_tools_test.cpp vc_authoring_input_tools_test.h
)

target_include_directories(mcp_vc_authoring_input_tools_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_vc_authoring_input_tools_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::Test
    nlohmann_json::nlohmann_json
)
mcp_test_tools(mcp_vc_authoring_input_tools_test vc_input_tools)

# VC authoring apply tools tests — apply token update-tool surface
add_executable(mcp_vc_authoring_apply_tools_test WIN32
    vc_authoring_apply_tools_test.cpp vc_authoring_apply_tools_test.h
)

target_include_directories(mcp_vc_authoring_apply_tools_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_vc_authoring_apply_tools_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::Test
    nlohmann_json::nlohmann_json
)
mcp_test_tools(mcp_vc_authoring_apply_tools_test vc_update_tools)

# Reflow Column Detection tests — exercises overlap-with-tolerance column clustering
add_executable(mcp_reflow_column_test WIN32
    mcp_reflow_column_test.cpp mcp_reflow_column_test.h
)

target_include_directories(mcp_reflow_column_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_reflow_column_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Test
    qlcplusengine
)

# Grid Layout tests — exercises pure grid layout algorithms (compaction, collision resolution)
add_executable(gridlayout_test WIN32
    gridlayout_test.cpp gridlayout_test.h
    ${CMAKE_SOURCE_DIR}/qmlui/virtualconsole/gridlayout.cpp
)

target_include_directories(gridlayout_test PRIVATE
    ${CMAKE_SOURCE_DIR}/qmlui/virtualconsole
)

target_link_libraries(gridlayout_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Test
)

# UiManager Preset tests — exercises theme preset infrastructure
add_executable(mcp_uimanager_preset_test WIN32
    uimanager_preset_test.cpp uimanager_preset_test.h
    ${CMAKE_SOURCE_DIR}/qmlui/uimanager.cpp
)

target_include_directories(mcp_uimanager_preset_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/qmlui
)

target_link_libraries(mcp_uimanager_preset_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Test
    qlcplusengine
)

# Beat string conversions tests — exercises beatStringToValue / valueToBeatString
add_executable(mcp_conversions_test WIN32
    conversions_test.cpp conversions_test.h
)

target_include_directories(mcp_conversions_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)
target_compile_definitions(mcp_conversions_test PRIVATE
    TIME_UTILS_SOURCE_PATH="${CMAKE_SOURCE_DIR}/qmlui/js/TimeUtils.js")

target_link_libraries(mcp_conversions_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Test
    qlcplusengine
    nlohmann_json::nlohmann_json
)

# Flow Console tests are integration tests run against the live MCP server.
# See mcp/test/flow_console_integration_test.sh

# Dispatch smoke tests — end-to-end ToolManager dispatch for major tool families
add_executable(mcp_dispatch_smoke_test WIN32
    dispatch_smoke_test.cpp dispatch_smoke_test.h
    functionmanager_stub.cpp
)

target_include_directories(mcp_dispatch_smoke_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_dispatch_smoke_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::Test
    nlohmann_json::nlohmann_json
)
mcp_test_tools(mcp_dispatch_smoke_test
    query_tools function_tools io_tools channel_tools palette_tools live_tools
    show_tools stage_tools workspace_tools input_profile_tools
)

# VCPage ExternalInputMode tests — exercises string conversion, XML round-trip, PageInfo struct
add_executable(mcp_vcpage_input_mode_test WIN32
    vcpage_input_mode_test.cpp vcpage_input_mode_test.h
)

target_include_directories(mcp_vcpage_input_mode_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
    ${CMAKE_SOURCE_DIR}/qmlui/virtualconsole
)

target_link_libraries(mcp_vcpage_input_mode_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::Test
    qlcplusengine
)

# VCRecordPanel tests — DmxCapture, scene/chaser creation, XML round-trip, widget type registration
add_executable(mcp_vcrecordpanel_test WIN32
    vcrecordpanel_test.cpp vcrecordpanel_test.h
)

target_include_directories(mcp_vcrecordpanel_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/qmlui/virtualconsole
)

target_link_libraries(mcp_vcrecordpanel_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::Test
    qlcplusengine
)

# IO Tool tests — universe growth via configure_universes and delete_universes
add_executable(mcp_io_tools_test WIN32
    io_tools_test.cpp io_tools_test.h
)

target_include_directories(mcp_io_tools_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_compile_definitions(mcp_io_tools_test PRIVATE
    IOPLUGINSTUB_DIR="$<TARGET_FILE_DIR:iopluginstub>")
add_dependencies(mcp_io_tools_test iopluginstub)

target_link_libraries(mcp_io_tools_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::Test
    nlohmann_json::nlohmann_json
)
mcp_test_tools(mcp_io_tools_test io_tools)

# Delete Tool tests — delete_fixtures, delete_fixture_groups, vc_delete_pages
add_executable(mcp_delete_tools_test WIN32
    delete_tools_test.cpp delete_tools_test.h
    functionmanager_stub.cpp
    ${CMAKE_SOURCE_DIR}/qmlui/virtualconsole/gridlayout.cpp
)

target_include_directories(mcp_delete_tools_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
    ${CMAKE_SOURCE_DIR}/qmlui/virtualconsole
)

target_link_libraries(mcp_delete_tools_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::Test
    nlohmann_json::nlohmann_json
)
mcp_test_tools(mcp_delete_tools_test query_tools function_tools vc_layout_tools)

# Workspace Tool tests — save/load/new project file tools over WorkspaceBridge
add_executable(mcp_workspace_tools_test WIN32
    workspace_tools_test.cpp workspace_tools_test.h
)

target_include_directories(mcp_workspace_tools_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_workspace_tools_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::Test
    nlohmann_json::nlohmann_json
)
mcp_test_tools(mcp_workspace_tools_test workspace_tools)

add_executable(mcp_stage_tools_test WIN32
    stage_tools_test.cpp stage_tools_test.h
)

target_include_directories(mcp_stage_tools_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_stage_tools_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::Test
    nlohmann_json::nlohmann_json
)
mcp_test_tools(mcp_stage_tools_test stage_tools)

add_executable(mcp_show_tools_test WIN32
    show_tools_test.cpp show_tools_test.h
)

target_include_directories(mcp_show_tools_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_show_tools_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::Test
    nlohmann_json::nlohmann_json
)
mcp_test_tools(mcp_show_tools_test show_tools)

add_executable(mcp_live_tools_test WIN32
    live_tools_test.cpp live_tools_test.h
)

target_include_directories(mcp_live_tools_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_live_tools_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::Test
    nlohmann_json::nlohmann_json
)
mcp_test_tools(mcp_live_tools_test live_tools)

add_executable(mcp_input_profile_tools_test WIN32
    input_profile_tools_test.cpp input_profile_tools_test.h
)

target_include_directories(mcp_input_profile_tools_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_input_profile_tools_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::Test
    nlohmann_json::nlohmann_json
)
mcp_test_tools(mcp_input_profile_tools_test input_profile_tools)

# Profiling tool (timing_diagnostics) — exercises the real registration and
# dispatch path plus field/enum validation. Compiles the tool source directly
# and links the engine (TimingDiag) and fastmcpp core, avoiding the Qt Quick
# dependency of the full qlcplusmcp library.
add_executable(mcp_profiling_tools_test WIN32
    profiling_tools_test.cpp profiling_tools_test.h
    ${CMAKE_SOURCE_DIR}/mcp/tools/profiling_tools.cpp
)

target_include_directories(mcp_profiling_tools_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_profiling_tools_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Test
    fastmcpp_core
    qlcplusengine
    nlohmann_json::nlohmann_json
)

# Function authoring tools — registered function tools over a real Doc and
# MasterTimer: admission while functions run, preflight, detail/update readback.
add_executable(mcp_function_authoring_test WIN32
    function_authoring_test.cpp function_authoring_test.h
    functionmanager_stub.cpp
)

target_include_directories(mcp_function_authoring_test PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/interfaces
    ${CMAKE_SOURCE_DIR}/engine/src
    ${CMAKE_SOURCE_DIR}/mcp
    ${CMAKE_SOURCE_DIR}/mcp/tools
)

target_link_libraries(mcp_function_authoring_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Test
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Widgets
    qlcplusengine
    nlohmann_json::nlohmann_json
)
mcp_test_tools(mcp_function_authoring_test function_tools)

option(MCP_AUTHORING_OWNER_TESTS
    "Enable MCP-owned real App/VCBridge owner harness test target"
    OFF)

if(MCP_AUTHORING_OWNER_TESTS)
    if(CMAKE_VERSION VERSION_LESS 3.19)
        message(FATAL_ERROR
            "MCP_AUTHORING_OWNER_TESTS requires CMake >= 3.19 (cmake_language(DEFER)). "
            "Re-run with newer CMake or set -DMCP_AUTHORING_OWNER_TESTS=OFF.")
    endif()

    if(NOT qmlui OR NOT mcp_server)
        message(FATAL_ERROR
            "MCP_AUTHORING_OWNER_TESTS requires -Dqmlui=ON and -Dmcp_server=ON.")
    endif()

    function(mcp_register_authoring_owner_test)
        if(NOT TARGET qlcplus5)
            message(FATAL_ERROR
                "MCP_AUTHORING_OWNER_TESTS requires target qlcplus5. "
                "Configure with -Dqmlui=ON and keep qmlui enabled.")
        endif()
        set(_owner_harness_root "${CMAKE_BINARY_DIR}/mcp/test/owner_harness")
        set(_owner_harness_bin_dir "${_owner_harness_root}/bin")
        set(_owner_harness_plugins_dir "${_owner_harness_root}/PlugIns")
        set(_owner_probe_plugins_dir "${_owner_harness_root}/probeplugin")

        get_target_property(_ui_sources qlcplus5 SOURCES)
        get_target_property(_ui_source_dir qlcplus5 SOURCE_DIR)
        set(_test_ui_sources)
        foreach(source IN LISTS _ui_sources)
            if(source MATCHES "(^|/)main\\.cpp$" OR source MATCHES "\\.qm$")
                continue()
            endif()
            if(NOT IS_ABSOLUTE "${source}")
                set(source "${_ui_source_dir}/${source}")
            endif()
            get_source_file_property(_is_generated "${source}" TARGET_DIRECTORY qlcplus5 GENERATED)
            if(_is_generated)
                set_source_files_properties("${source}" PROPERTIES GENERATED TRUE)
            endif()
            list(APPEND _test_ui_sources "${source}")
        endforeach()

        add_library(mcp_authoring_probe_plugin SHARED
            ${CMAKE_SOURCE_DIR}/plugins/interfaces/qlcioplugin.cpp
            ${CMAKE_SOURCE_DIR}/plugins/interfaces/qlcioplugin.h
            ${CMAKE_SOURCE_DIR}/mcp/test/mcp_authoring_probe_plugin.cpp
            ${CMAKE_SOURCE_DIR}/mcp/test/mcp_authoring_probe_plugin.h
        )
        target_include_directories(mcp_authoring_probe_plugin PRIVATE
            ${CMAKE_SOURCE_DIR}/plugins/interfaces
        )
        target_link_libraries(mcp_authoring_probe_plugin PRIVATE
            Qt${QT_MAJOR_VERSION}::Core
            Qt${QT_MAJOR_VERSION}::Gui
        )
        set_target_properties(mcp_authoring_probe_plugin PROPERTIES
            LIBRARY_OUTPUT_DIRECTORY "${_owner_probe_plugins_dir}"
            RUNTIME_OUTPUT_DIRECTORY "${_owner_probe_plugins_dir}"
        )

        add_executable(mcp_authoring_settings_probe WIN32
            ${CMAKE_SOURCE_DIR}/mcp/test/mcp_authoring_settings_probe.cpp
        )
        target_include_directories(mcp_authoring_settings_probe PRIVATE
            ${CMAKE_SOURCE_DIR}/engine/src
        )
        target_link_libraries(mcp_authoring_settings_probe PRIVATE
            Qt${QT_MAJOR_VERSION}::Core
        )
        set_target_properties(mcp_authoring_settings_probe PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/mcp/test"
        )

        add_executable(mcp_authoring_controlled_launcher WIN32
            ${CMAKE_SOURCE_DIR}/mcp/test/mcp_authoring_controlled_launcher.cpp
            ${_test_ui_sources}
        )
        add_dependencies(mcp_authoring_controlled_launcher qlcplus5 mcp_authoring_probe_plugin)
        target_include_directories(mcp_authoring_controlled_launcher PRIVATE
            "$<TARGET_PROPERTY:qlcplus5,INCLUDE_DIRECTORIES>"
            ${_ui_source_dir}
            ${CMAKE_SOURCE_DIR}/plugins/interfaces
            ${CMAKE_SOURCE_DIR}/engine/src
            ${CMAKE_SOURCE_DIR}/mcp
            ${CMAKE_SOURCE_DIR}/mcp/tools
            ${CMAKE_SOURCE_DIR}/qmlui/virtualconsole
        )
        target_compile_definitions(mcp_authoring_controlled_launcher PRIVATE
            "$<TARGET_PROPERTY:qlcplus5,COMPILE_DEFINITIONS>"
            MCP_AUTHORING_PROBE_PLUGIN_DIR="$<TARGET_FILE_DIR:mcp_authoring_probe_plugin>"
        )
        target_link_libraries(mcp_authoring_controlled_launcher PRIVATE
            "$<TARGET_PROPERTY:qlcplus5,LINK_LIBRARIES>"
            qlcplusmcp
            nlohmann_json::nlohmann_json
        )
        set_target_properties(mcp_authoring_controlled_launcher PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${_owner_harness_bin_dir}"
        )

        add_executable(mcp_authoring_owner_test WIN32
            ${CMAKE_SOURCE_DIR}/mcp/test/vc_authoring_owner_test.cpp
            ${CMAKE_SOURCE_DIR}/mcp/test/vc_authoring_owner_test.h
            ${_test_ui_sources}
        )
        add_dependencies(mcp_authoring_owner_test qlcplus5 mcp_authoring_probe_plugin)
        target_include_directories(mcp_authoring_owner_test PRIVATE
            "$<TARGET_PROPERTY:qlcplus5,INCLUDE_DIRECTORIES>"
            ${_ui_source_dir}
            ${CMAKE_SOURCE_DIR}/plugins/interfaces
            ${CMAKE_SOURCE_DIR}/engine/src
            ${CMAKE_SOURCE_DIR}/mcp
            ${CMAKE_SOURCE_DIR}/mcp/tools
            ${CMAKE_SOURCE_DIR}/qmlui/virtualconsole
        )
        target_compile_definitions(mcp_authoring_owner_test PRIVATE
            "$<TARGET_PROPERTY:qlcplus5,COMPILE_DEFINITIONS>"
            MCP_AUTHORING_PROBE_PLUGIN_DIR="$<TARGET_FILE_DIR:mcp_authoring_probe_plugin>"
            MCP_AUTHORING_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
        )
        target_link_libraries(mcp_authoring_owner_test PRIVATE
            "$<TARGET_PROPERTY:qlcplus5,LINK_LIBRARIES>"
            Qt${QT_MAJOR_VERSION}::Test
            qlcplusmcp
            nlohmann_json::nlohmann_json
        )
        set_target_properties(mcp_authoring_owner_test PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${_owner_harness_bin_dir}"
        )
        add_test(NAME mcp_authoring_owner_test COMMAND mcp_authoring_owner_test)
        set_tests_properties(mcp_authoring_owner_test PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")

        add_executable(mcp_live_control_tools_test WIN32
            ${CMAKE_SOURCE_DIR}/mcp/test/live_control_tools_test.cpp
            ${CMAKE_SOURCE_DIR}/mcp/test/live_control_tools_test.h
            ${_test_ui_sources}
        )
        add_dependencies(mcp_live_control_tools_test qlcplus5)
        target_include_directories(mcp_live_control_tools_test PRIVATE
            "$<TARGET_PROPERTY:qlcplus5,INCLUDE_DIRECTORIES>"
            ${_ui_source_dir}
            ${CMAKE_SOURCE_DIR}/mcp
            ${CMAKE_SOURCE_DIR}/mcp/tools
        )
        target_compile_definitions(mcp_live_control_tools_test PRIVATE
            "$<TARGET_PROPERTY:qlcplus5,COMPILE_DEFINITIONS>"
        )
        target_link_libraries(mcp_live_control_tools_test PRIVATE
            "$<TARGET_PROPERTY:qlcplus5,LINK_LIBRARIES>"
            Qt${QT_MAJOR_VERSION}::Test
            qlcplusmcp
            nlohmann_json::nlohmann_json
        )
        add_test(NAME mcp_live_control_tools_test COMMAND mcp_live_control_tools_test)
        set_target_properties(mcp_live_control_tools_test PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/mcp/test")
        set_tests_properties(mcp_live_control_tools_test PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
    endfunction()

    cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL mcp_register_authoring_owner_test)
endif()

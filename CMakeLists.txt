cmake_minimum_required(VERSION 3.28)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(Version)

project(IllustratorPowerToys VERSION ${IPT_VERSION_NUMERIC3} LANGUAGES CXX)
if(APPLE)
    enable_language(OBJCXX)
endif()

option(IPT_WITH_SDK    "Build the plugin (needs AI_SDK_ROOT)" ON)
option(IPT_SPIKES      "Build the spike probes" OFF)
option(IPT_TEST_HOOKS  "Build test-only bridge methods and the template module" OFF)
option(IPT_BUILD_TESTS "Build the native unit tests" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_OBJCXX_STANDARD 20)

if(MSVC)
    # 8-byte packing matches the SDK samples, and applies to every target so
    # structs shared between the logic library and the plugin agree.
    add_compile_options(/utf-8 /Zp8 /Zc:__cplusplus /EHsc)
endif()

include(Modules)
ipt_discover_modules()

# Vendored single-header JSON (third_party/nlohmann, MIT).
add_library(ipt_json INTERFACE)
target_include_directories(ipt_json SYSTEM INTERFACE "${CMAKE_SOURCE_DIR}/third_party")

# Warnings for our own code.
add_library(ipt_warnings INTERFACE)
if(MSVC)
    target_compile_options(ipt_warnings INTERFACE /W4)
else()
    target_compile_options(ipt_warnings INTERFACE -Wall -Wextra)
endif()

# ---------------------------------------------------------------------------
# ipt_logic: pure C++ with no SDK, unit-tested on every system in CI.

file(GLOB IPT_CORE_LIB_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/core/lib/*.cpp")
set(IPT_LOGIC_SOURCES ${IPT_CORE_LIB_SOURCES} ${IPT_MODULE_LOGIC_SOURCES})

if(IPT_LOGIC_SOURCES)
    add_library(ipt_logic STATIC ${IPT_LOGIC_SOURCES})
    target_include_directories(ipt_logic PUBLIC
        "${CMAKE_SOURCE_DIR}/core/include"
        "${CMAKE_SOURCE_DIR}/core"
        "${IPT_GENERATED_DIR}/include")
    target_link_libraries(ipt_logic PUBLIC ipt_json PRIVATE ipt_warnings)
endif()

# ---------------------------------------------------------------------------
# ipt_tests: Catch2, fetched at configure time, tests only.

file(GLOB IPT_CORE_TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/tests/native/*.cpp")
set(IPT_TEST_SOURCES ${IPT_CORE_TEST_SOURCES} ${IPT_MODULE_TEST_SOURCES})

enable_testing()
if(IPT_BUILD_TESTS AND IPT_TEST_SOURCES AND TARGET ipt_logic)
    include(FetchContent)
    FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.8.1
        GIT_SHALLOW    TRUE
        EXCLUDE_FROM_ALL
        SYSTEM)
    FetchContent_MakeAvailable(Catch2)

    add_executable(ipt_tests ${IPT_TEST_SOURCES})
    target_link_libraries(ipt_tests PRIVATE ipt_logic Catch2::Catch2WithMain ipt_warnings)
    # Tests that read files the build ships, such as the window rules.
    target_compile_definitions(ipt_tests PRIVATE IPT_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
    add_test(NAME native COMMAND ipt_tests)
endif()

# ---------------------------------------------------------------------------
# IllustratorPowerToys: the plugin, .aip on both systems.

if(IPT_WITH_SDK)
    include(AiSdk)
    include(Pipl)
    include(Signing)

    file(GLOB IPT_HOST_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/core/host/*.cpp")
    if(WIN32)
        file(GLOB IPT_PLATFORM_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/core/platform/win/*.cpp")
    elseif(APPLE)
        file(GLOB IPT_PLATFORM_SOURCES CONFIGURE_DEPENDS
             "${CMAKE_SOURCE_DIR}/core/platform/mac/*.mm"
             "${CMAKE_SOURCE_DIR}/core/platform/mac/*.cpp")
    endif()

    ipt_generate_pipl(IPT_PIPL_FILE "${CMAKE_SOURCE_DIR}/core/resources/pipl.json")

    set(IPT_PLUGIN_SOURCES
        ${IPT_HOST_SOURCES}
        ${IPT_PLATFORM_SOURCES}
        ${IPT_MODULE_HOST_SOURCES}
        "${IPT_EMBEDDED_MODULES_CPP}"
        ${AI_SDK_SOURCES})

    if(WIN32)
        set(IPT_RC "${IPT_GENERATED_DIR}/pipl/IllustratorPowerToys.rc")
        configure_file("${CMAKE_SOURCE_DIR}/core/resources/version.rc.in" "${IPT_RC}" @ONLY)
        set_source_files_properties("${IPT_RC}" PROPERTIES OBJECT_DEPENDS "${IPT_PIPL_FILE}")
        list(APPEND IPT_PLUGIN_SOURCES "${IPT_RC}" "${CMAKE_SOURCE_DIR}/core/resources/exports.def")
    else()
        list(APPEND IPT_PLUGIN_SOURCES "${IPT_PIPL_FILE}")
    endif()

    add_library(IllustratorPowerToys MODULE ${IPT_PLUGIN_SOURCES})

    target_include_directories(IllustratorPowerToys PRIVATE
        "${CMAKE_SOURCE_DIR}/core/include"
        "${CMAKE_SOURCE_DIR}/core"
        "${IPT_GENERATED_DIR}/include")
    target_link_libraries(IllustratorPowerToys PRIVATE ai_sdk ipt_json)
    target_include_directories(IllustratorPowerToys SYSTEM PRIVATE "${AI_SDK_COMMON_INCLUDE_DIR}")
    if(IPT_TEST_HOOKS)
        target_compile_definitions(IllustratorPowerToys PRIVATE IPT_TEST_HOOKS=1)
    endif()
    if(IPT_SPIKES)
        target_compile_definitions(IllustratorPowerToys PRIVATE IPT_SPIKES=1)
    endif()
    if(TARGET ipt_logic)
        target_link_libraries(IllustratorPowerToys PRIVATE ipt_logic)
    endif()

    # Our own sources get full warnings; the SDK's own sources build quietly.
    if(MSVC)
        set(_ipt_own_warnings /W4)
    else()
        set(_ipt_own_warnings -Wall -Wextra)
    endif()
    set_source_files_properties(${IPT_HOST_SOURCES} ${IPT_PLATFORM_SOURCES} ${IPT_MODULE_HOST_SOURCES}
        PROPERTIES COMPILE_OPTIONS "${_ipt_own_warnings}")

    set_target_properties(IllustratorPowerToys PROPERTIES
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>")

    if(WIN32)
        set_target_properties(IllustratorPowerToys PROPERTIES PREFIX "" SUFFIX ".aip")
        # As the SDK samples: wchar_t is not a built-in type, and sized
        # deallocation is off.
        target_compile_options(IllustratorPowerToys PRIVATE /Zc:wchar_t- /Zc:sizedDealloc- /wd4290 /wd4800)
        target_link_libraries(IllustratorPowerToys PRIVATE shell32 ole32 user32)
    elseif(APPLE)
        set(IPT_INFO_PLIST "${IPT_GENERATED_DIR}/Info.plist")
        configure_file("${CMAKE_SOURCE_DIR}/core/resources/Info.plist.in" "${IPT_INFO_PLIST}" @ONLY)
        set_source_files_properties("${IPT_PIPL_FILE}" PROPERTIES HEADER_FILE_ONLY TRUE)
        set_target_properties(IllustratorPowerToys PROPERTIES
            BUNDLE TRUE
            BUNDLE_EXTENSION aip
            MACOSX_BUNDLE_INFO_PLIST "${IPT_INFO_PLIST}"
            XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "com.illustratorpowertoys.plugin")
        target_link_libraries(IllustratorPowerToys PRIVATE "-framework Cocoa")
        ipt_bundle_pipl(IllustratorPowerToys "${IPT_PIPL_FILE}")
    endif()

    get_property(_ipt_module_cmake GLOBAL PROPERTY IPT_MODULE_CMAKE_FILES)
    foreach(_file IN LISTS _ipt_module_cmake)
        include("${_file}")
    endforeach()

    ipt_sign_target(IllustratorPowerToys)
endif()

message(STATUS "Modules in the plugin: ${IPT_MODULE_IDS}")

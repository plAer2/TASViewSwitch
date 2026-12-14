cmake_minimum_required(VERSION 3.20)

project(TASViewSwitch VERSION 1.2.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (NOT DEFINED VIRTOOLS_SDK_PATH AND DEFINED ENV{VIRTOOLS_SDK_PATH})
    set(VIRTOOLS_SDK_PATH "$ENV{VIRTOOLS_SDK_PATH}")
endif()
if (DEFINED VIRTOOLS_SDK_PATH)
    list(APPEND CMAKE_MODULE_PATH "${VIRTOOLS_SDK_PATH}/CMake")
endif()

# BML+ 0.3.x SDK. The legacy IMod API used by TASSupport and ControlDirCamera is
# the API this Mod targets. Building with the 0.3.4 SDK keeps the Mod loadable
# by every 0.3.x Loader; newer SDKs work too but raise the minimum version.
find_package(BML CONFIG REQUIRED)

if (TARGET BML::BML)
    set(TASVIEW_BML_TARGET BML::BML)
elseif (TARGET BML)
    set(TASVIEW_BML_TARGET BML)
else()
    message(FATAL_ERROR "The BML SDK does not provide a BML target")
endif()

option(TASVIEW_BUILD_TESTS "Build the host-side scheduling and yaw tests" ON)

if (TASVIEW_BUILD_TESTS)
    enable_testing()
    add_executable(TASViewSwitchTests tests/SwitchScheduleTests.cpp)
    target_include_directories(TASViewSwitchTests PRIVATE src)
    add_test(NAME TASViewSwitchTests COMMAND TASViewSwitchTests)
endif()

set(TASVIEW_MOD_SOURCES
        src/TASViewSwitch.cpp
        src/TASViewSwitch.h
        src/TASSupportBridge.cpp
        src/TASSupportBridge.h
        src/TASSupportLayouts.h
        src/TASSupportState2024_10.cpp
        src/TASSupportState2024_12.cpp
        src/TASSupportState2025.cpp
        src/SwitchSchedule.h
        src/YawRamp.h
        src/YawMath.h
)

if (COMMAND bml_add_mod)
    bml_add_mod(TASViewSwitch ${TASVIEW_MOD_SOURCES})
else()
    # BML+ 0.3.4-0.3.13 SDKs do not install the bml_add_mod helper. Build the
    # same module shape manually.
    add_library(TASViewSwitch SHARED ${TASVIEW_MOD_SOURCES})
    target_link_libraries(TASViewSwitch PRIVATE ${TASVIEW_BML_TARGET})
    target_compile_features(TASViewSwitch PRIVATE cxx_std_20)
    target_link_options(TASViewSwitch PRIVATE
            "/EXPORT:BMLEntry"
            "/EXPORT:BMLExit"
    )
    set_target_properties(TASViewSwitch PROPERTIES
            CXX_EXTENSIONS OFF
            PREFIX ""
            SUFFIX ".bmodp"
            FOLDER "Mods"
            MSVC_RUNTIME_LIBRARY "MultiThreadedDLL"
    )
endif()

target_include_directories(TASViewSwitch PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

if (COMMAND bml_install_mod)
    bml_install_mod(TASViewSwitch)
else()
    install(TARGETS TASViewSwitch RUNTIME DESTINATION Mods)
endif()

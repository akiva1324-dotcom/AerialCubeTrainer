cmake_minimum_required(VERSION 3.20)
project(AerialCubeTrainer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Path to the BakkesMod SDK (contains include/ and lib/pluginsdk.lib).
# Override with: cmake -DBAKKESMOD_SDK=C:/path/to/bakkesmodsdk ..
if(NOT DEFINED BAKKESMOD_SDK)
    if(DEFINED ENV{BAKKESMOD_SDK})
        set(BAKKESMOD_SDK "$ENV{BAKKESMOD_SDK}")
    else()
        set(BAKKESMOD_SDK "$ENV{APPDATA}/bakkesmod/bakkesmod/bakkesmodsdk")
    endif()
endif()

add_library(AerialCubeTrainer SHARED
    AerialCubeTrainer.cpp
    AerialCubeTrainer.h
)

target_include_directories(AerialCubeTrainer PRIVATE "${BAKKESMOD_SDK}/include")
target_link_libraries(AerialCubeTrainer PRIVATE "${BAKKESMOD_SDK}/lib/pluginsdk.lib")

# BakkesMod plugins are x64 DLLs with no "lib" prefix.
set_target_properties(AerialCubeTrainer PROPERTIES PREFIX "" OUTPUT_NAME "AerialCubeTrainer")

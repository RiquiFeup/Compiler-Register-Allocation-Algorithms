cmake_minimum_required(VERSION 3.10)
project(CompilerRegisterAllocation)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set warning flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")

# Include directories
include_directories(include)
include_directories(src)

# Source files
set(SOURCES
    src/main.cpp
    src/Menu.cpp
    src/Parser.cpp
    src/WebBuilder.cpp
    src/InterferenceGraph.cpp
    src/ColorGraph.cpp
)

# Create the executable
add_executable(main ${SOURCES})

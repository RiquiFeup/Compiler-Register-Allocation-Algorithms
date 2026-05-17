cmake_minimum_required(VERSION 3.10)
project(CompilerRegisterAllocation)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set warning flags
if(MSVC)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W4")
else()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")
endif()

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
    src/WebSplitting.cpp
    src/WebSpilling.cpp
    src/Free.cpp
)

# Create the executable
add_executable(main ${SOURCES})

cmake_minimum_required(VERSION 4.1)
project(cs3307IndependentAssignment)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(wxWidgets REQUIRED COMPONENTS core base)
include(${wxWidgets_USE_FILE})

add_executable(cs3307IndependentAssignment main.cpp)
target_link_libraries(cs3307IndependentAssignment ${wxWidgets_LIBRARIES})

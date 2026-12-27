cmake_minimum_required(VERSION 4.0)
project(NTR-toolchain)
set(CMAKE_CXX_STANDARD 17) #
set(CMAKE_CXX_STANDARD_REQUIRED ON)


add_executable(parser src/main.cpp
        src/parser.cpp
        src/TokenTable.cpp
        src/Node.cpp
        src/exceptions.cpp
        src/Visitor.cpp
        inc/IntermediateRepresentation.h
        inc/IRVisitor.h)

target_include_directories(parser PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/inc)
target_compile_options(parser PRIVATE -Wall -Wextra -O2)
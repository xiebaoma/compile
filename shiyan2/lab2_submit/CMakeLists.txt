cmake_minimum_required(VERSION 3.16)
project(lab02)

set(CMAKE_CXX_STANDARD 14)

add_executable(Compilerlab4
    compilelab2.cpp
)

target_compile_features(Compilerlab4 PRIVATE cxx_std_14)

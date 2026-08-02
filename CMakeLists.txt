cmake_minimum_required(VERSION 3.27)
project(HEA)

set(CMAKE_CXX_STANDARD 17)

add_executable(HEA main.cpp
        data.h
        data.cpp
        initializer.cpp
        initializer.h
        operators.cpp
        operators.h
        localSearch.cpp
        localSearch.h
        SOPParser.cpp
        SOPParser.h
        GTSPSolver.cpp
        GTSPSolver.h
        crossover.cpp
        crossover.h
        mutation.cpp
        mutation.h
        LKH.cpp
        LKH.h
        tourImprovement.cpp
        tourImprovement.h
)

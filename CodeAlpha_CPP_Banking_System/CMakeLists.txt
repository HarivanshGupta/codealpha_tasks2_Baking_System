cmake_minimum_required(VERSION 3.15)
project(CodeAlpha_CPP_Banking_System CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

include_directories(${CMAKE_SOURCE_DIR}/include)

set(CORE_SOURCES
    src/Config.cpp
    src/Customer.cpp
    src/Account.cpp
    src/Transaction.cpp
    src/Validator.cpp
    src/AuthenticationManager.cpp
    src/FileManager.cpp
    src/Bank.cpp
    src/Admin.cpp
)

# Main console application
add_executable(banking_system src/main.cpp ${CORE_SOURCES})

# Lightweight test runner (see tests/README.md)
add_executable(banking_tests tests/test_main.cpp ${CORE_SOURCES})

# Ensure a data/ directory exists next to the build output for local runs.
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/data)

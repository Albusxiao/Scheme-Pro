cmake_minimum_required(VERSION 4.1.2)
project(Scheme_Pro CXX)
enable_testing()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
add_library(UTILITY 
        src/Exception.cpp
        src/Frame.cpp
        src/Datum.cpp
)
target_sources(UTILITY
        PUBLIC
        FILE_SET HEADERS 
                BASE_DIRS include
                FILES include/Frame.h
                      include/Exception.h
                        include/Datum.h
)
add_library(SCHEME_LIB
        src/Reader.cpp
        src/Expander.cpp
        src/Analyzer.cpp
        src/Evaluator.cpp)
target_sources(SCHEME_LIB
        PUBLIC
        FILE_SET HEADERS
            BASE_DIRS include
            FILES                 
                include/Reader.h
                include/Expander.h
                include/Analyzer.h
                include/Evaluator.h
)
target_link_libraries(SCHEME_LIB PUBLIC UTILITY)
add_executable(SCHEME_INT
        src/main.cpp
)
target_link_libraries(SCHEME_INT PRIVATE SCHEME_LIB)
set_target_properties(SCHEME_INT PROPERTIES
        OUTPUT_NAME code
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}
)
add_executable(code
        src/oj_main.cpp
)
target_link_libraries(code PRIVATE SCHEME_LIB)
add_executable(SCHEME_TEST
        test/unit/test_reader.cpp
)
target_link_libraries(SCHEME_TEST PRIVATE SCHEME_LIB)
add_test(NAME reader_unit COMMAND SCHEME_TEST)
add_executable(test_analyzer
        test/unit/test_analyzer.cpp
)
target_link_libraries(test_analyzer PRIVATE SCHEME_LIB)
add_test(NAME analyzer_unit COMMAND test_analyzer)
add_executable(test_Expander
        test/unit/test_Expander.cpp
)
target_link_libraries(test_Expander PRIVATE SCHEME_LIB)
add_test(NAME expander_unit COMMAND test_Expander)
add_executable(test_evaluator
        test/unit/test_evaluator.cpp
)
target_link_libraries(test_evaluator PRIVATE SCHEME_LIB)
add_test(NAME evaluator_unit COMMAND test_evaluator)

add_executable(reader_auto_test
        test/reader/test_reader_auto.cpp
)
target_link_libraries(reader_auto_test PRIVATE SCHEME_LIB)
set_target_properties(reader_auto_test PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/test
)
add_test(NAME reader_focused COMMAND reader_auto_test)

add_executable(analyzer_auto_test
        test/analyzer/test_analyzer_auto.cpp
)
target_link_libraries(analyzer_auto_test PRIVATE SCHEME_LIB)
set_target_properties(analyzer_auto_test PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/test
)
add_test(NAME analyzer_focused COMMAND analyzer_auto_test)

find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
    add_test(
            NAME scheme_integration
            COMMAND Python3::Interpreter
                    ${CMAKE_SOURCE_DIR}/test/integration/run_tests.py
                    --exe $<TARGET_FILE:SCHEME_INT>
    )
    set_tests_properties(scheme_integration PROPERTIES TIMEOUT 180)
endif()

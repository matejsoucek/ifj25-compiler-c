cmake_minimum_required(VERSION 3.14)
cmake_policy(SET CMP0135 NEW)
project(IFJ25_compiler C CXX)

# --- C / C++ standards ---
set(CMAKE_C_STANDARD 23)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_C_FLAGS "-std=c2x")
set(CMAKE_C_FLAGS "-Wall -Wextra -Werror -g")

# Create a library from source files
add_library(c_library
        # Add your source files here
        src/codegenerator.c
        src/codegenerator.h
        src/example.c
        src/example.h
        src/error_codes.h
        src/types/list.h
        src/types/list.c
        src/types/token.h
        src/types/token.c
        src/types/expression-tree.h
        src/types/statement.h
        src/parser/parser.h
        src/parser/precedence_analysis.h
        src/parser/precedence_analysis.c
        src/parser/symtable.c
        src/parser/symtable.h
        src/types/statement.c
        src/types/expression-tree.c
        src/parser/parser.c
        src/types/parser-token.h
        src/types/parser-token.c
        src/types/ast.c
        src/types/ast.h
        src/scanner.h
        src/scanner.c
        src/print_ast.c
        src/print_ast.h
)

# This tells other targets that link against "c_library" where to find its headers
target_include_directories(c_library PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# ===================================================================
# --- Main program ---
# ===================================================================
add_executable(IFJ25_compiler src/main.c)
target_link_libraries(IFJ25_compiler c_library)

# copy the compiled binary to the build directory
add_custom_command(TARGET IFJ25_compiler POST_BUILD COMMAND
        ${CMAKE_COMMAND} -E copy
        $<TARGET_FILE:IFJ25_compiler>
        ${CMAKE_SOURCE_DIR}/build/$<TARGET_FILE_NAME:IFJ25_compiler>)

# ===================================================================
# --- Testing Setup ---
# ===================================================================
enable_testing()
include(FetchContent)
FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)

# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# --- Test Executable ---
add_executable(
        run_tests
        # Add your unit test source files here
        tests/unit/example_test.cpp
        tests/unit/symtable_tests/init_tests.cpp
        tests/unit/symtable_tests/get_index_tests.cpp
        tests/unit/symtable_tests/get_step_tests.cpp
        tests/unit/symtable_tests/init_item_tests.cpp
        tests/unit/symtable_tests/find_tests.cpp
        tests/unit/symtable_tests/insert_tests.cpp
        tests/unit/symtable_tests/free_tests.cpp
        tests/unit/symtable_tests/expand_tests.cpp
        tests/unit/symtable_tests/new_prime_size_tests.cpp
        tests/unit/symtable_tests/is_prime_tests.cpp
        #[[tests/unit/codegen_tests/codegen_arithmetic_expression_test.cpp
        tests/unit/codegen_tests/codegen_program_test.cpp
        tests/unit/codegen_tests/codegen_statement_test.cpp]]
        tests/unit/expression_tests/basic_arithmetic_tests.cpp
        tests/unit/expression_tests/reducing_tests/reduce_terminals_tests.cpp
        tests/unit/expression_tests/reducing_tests/reduce_binary_operations_tests.cpp
        tests/unit/expression_tests/reducing_tests/reduce_brackets_tests.cpp
        tests/unit/expression_tests/reducing_tests/reducing_expression_test_base.cpp
        tests/unit/expression_tests/reducing_tests/reducing_expression_test_base.h
        tests/unit/expression_tests/expression_parsing_test_base.cpp
        tests/unit/expression_tests/expression_parsing_test_base.h
        tests/unit/expression_tests/advanced_arithmetic_tests.cpp
        tests/unit/expression_tests/basic_relation_tests.cpp
        tests/unit/expression_tests/basic_equality_tests.cpp
        tests/unit/expression_tests/stop_token_tests.cpp
        tests/unit/ast_tests/ast_init_tests.cpp
        tests/unit/ast_tests/ast_add_global_variable_tests.cpp
        tests/unit/ast_tests/ast_add_function_tests.cpp
        tests/unit/ast_tests/ast_destroy_tests.cpp
        tests/unit/ast_tests/ast_free_function_tests.cpp
        tests/unit/ast_tests/ast_clear_functions_tests.cpp
        tests/unit/list_tests/int_list_tests/list_int_basic_test.cpp
        tests/unit/expression_tests/semantic_checks/basic_value_semantic_tests.cpp
        tests/unit/scanner_test.cpp
        tests/unit/parser_tests/parser_tests.cpp
        tests/unit/expression_tests/semantic_checks/basic_variable_semantic_tests.cpp
        tests/unit/scanner_test.cpp
        tests/unit/expression_tests/funcall_tests/basic_funcall_tests.cpp
        tests/unit/expression_tests/funcall_tests/advanced_funcall_tests.cpp
        tests/unit/expression_tests/funcall_tests/buildin_funcall_tests.cpp
        tests/unit/expression_tests/string_concat_tests.cpp
)

# Link the test executable against your C library and Google Test
target_link_libraries(
        run_tests
        c_library         # This links the compiled C code
        GTest::gtest_main # This links Google Test
)

# Discover tests in the executable
include(GoogleTest)
gtest_discover_tests(run_tests)
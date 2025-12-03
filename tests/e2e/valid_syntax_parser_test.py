import pytest
import os
from main import run_compiler, run_with_interpret

VALID_DIR = "parser_tests/valid/"

VALID_FILES = [
    ("01_minimal.wren"              , ""),    # only prolog and empty class
    ("02_control_flow.wren"         , "0"),   # If/Else and While
    ("03_complex_expression.wren"   , "1"),   # complex expressions with multiple brackets
    ("04_is.wren"                   , "2string2"),
    ("05_getter-setter.wren"        , "10"),
    ("06_advanced-setter.wren"      , "10203060"),
    ("07_string_getter-setter.wren" , "00"),
    ("08_null_tests.wren"           , "OK"),
    ("09_string_mul.wren"           , "OKOKOK"),
]


@pytest.mark.parametrize("filename, expected_output", VALID_FILES)
def test_parser_valid(filename, expected_output):
    """
    We expect the compiler to return error code 0 and correct output from interpreter
    """

    full_path = os.path.join(VALID_DIR, filename)

    # compile test
    compile_result = run_compiler(full_path)
    assert compile_result.return_code == 0, (
        f"File {filename} failed to compile. Expected code 0, "
        f"got {compile_result.return_code}. \nStderr: {compile_result.stderr}"
    )

    # interpret test
    interpret_result = run_with_interpret(compile_result.stdout, inputs=[])

    assert interpret_result.return_code == 0, (
        f"Interpretation failed for {filename}. \nStderr: {interpret_result.stderr}"
    )

    # check output
    assert interpret_result.stdout.strip() == expected_output
import pytest
import os
from main import run_compiler

INVALID_DIR = "parser_tests/invalid/"

INVALID_FILES = [
    "01_missing_prolog.wren",       # missing import at the start
    "02_missing_class.wren",        # missing class definition
    "03_missing_else.wren",         # IF must also contain ELSE
    "04_bad_function_def.wren",     # missing brackets when defining function
    "05_bad_block_newline.wren",    # missing eol after '{'
    "06_advanced-setter.wren",
]


@pytest.mark.parametrize("filename", INVALID_FILES)
def test_parser_invalid(filename):
    """
    We expect the compiler to return error code 2 for invalid input files
    """

    full_path = os.path.join(INVALID_DIR, filename)

    result = run_compiler(full_path)

    assert result.return_code == 2, (
        f"File {filename} should end with error code 2 (syntax error), "
        f"but returned {result.return_code}. \nOutput: {result.stderr}"
    )
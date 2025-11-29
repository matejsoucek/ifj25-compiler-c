import pytest
import os
from main import run_compiler

INVALID_DIR = "scanner_tests/invalid/"

INVALID_FILES = [
    "01_bad_ident_start_digit.wren",
    "02_01_bad_ident_char.wren",
    "02_02_bad_ident_char.wren",
    "02_03_bad_ident_char.wren",
    "03_01_bad_num_float_leading_zero.wren",
    "03_02_bad_num_int_leading_zero.wren",
    "04_bad_string_eol.wren",
    "05_bad_comment_unclosed.wren",
    "06_identifiers.wren",
]


@pytest.mark.parametrize("filename", INVALID_FILES)
def test_scanner_invalid(filename):
    """
    Runs compiler on files from 'invalid' directory
    Every file should result in error code 1
    """

    full_path = os.path.join(INVALID_DIR, filename)

    result = run_compiler(full_path)

    assert result.return_code == 1, (
        f"File {filename} should end with error code 1 (lexical error), "
        f"but returned {result.return_code}. \nOutput: {result.stderr}"
    )
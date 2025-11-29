import pytest
import os
from main import run_compiler

VALID_DIR = "scanner_tests/valid/"

VALID_FILES = [
    "01_identifiers.wren",
    "02_numbers.wren",
    "03_strings.wren",
    "04_comments.wren",
]

@pytest.mark.parametrize("filename", VALID_FILES)
def test_scanner_valid(filename):
    """
    Runs compiler on files from the 'valid' directory
    Every file should result in error code 0
    """

    full_path = os.path.join(VALID_DIR, filename)

    result = run_compiler(full_path)

    assert result.return_code == 0, (
        f"File {filename} should end with error code 0, "
        f"but returned {result.return_code}. \nOutput: {result.stderr}"
    )

    # TODO: add interpret test
import pytest
import os
from main import run_compiler, run_with_interpret

VALID_DIR = "scanner_tests/valid/"

VALID_FILES = [
    ("01_identifiers.wren", "123"),
    ("02_numbers.wren"    , ""),
    ("03_strings.wren"    , ""),
    ("04_comments.wren"   , ""),
    ("05_zero.wren"       , "0"),
]

@pytest.mark.parametrize("filename, expected_output", VALID_FILES)
def test_scanner_valid(filename, expected_output):
    """
    Runs compiler on files from the 'valid' directory
    Every file should result in error code 0
    """

    full_path = os.path.join(VALID_DIR, filename)

    # compilation test
    compile_result = run_compiler(full_path)

    assert compile_result.return_code == 0, (
        f"File {filename} should end with error code 0, "
        f"but returned {compile_result.return_code}. \nOutput: {compile_result.stderr}"
    )

    # interpret test
    interpret_result = run_with_interpret(compile_result.stdout, inputs=[])
    assert interpret_result.return_code == 0, (
        f"Interpretation of {filename} failed (expected error code 0, returned code {interpret_result.return_code}).\n"
        f"Stderr: {interpret_result.stderr}"
    )

    # check output
    assert interpret_result.stdout.strip() == expected_output, (
        f"Wrong output from script: {filename}.\n"
        f"Expected: '{expected_output}'\n"
        f"Actual:   '{interpret_result.stdout.strip()}'"
    )
import pytest
from main import cli_output

def test_run_app():
    output = cli_output()
    assert output[1] == "Hello, World!\n"
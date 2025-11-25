import pytest
from main import run_compiler

def test_run_app():
    output = run_compiler("test")
    assert output[1] == "Hello, World!\n"
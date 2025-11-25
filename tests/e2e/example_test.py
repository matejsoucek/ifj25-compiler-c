import pytest
from main import run_compiler, run_with_interpret

def read_write_test():
    # test compiler
    compiler_out = run_compiler("../wren_scripts/code1.wren")
    assert compiler_out.return_code == 0

    # test interpret
    interpret_out = run_with_interpret(compiler_out.stdout, ["5"])
    assert interpret_out.return_code == 0
    assert interpret_out.stdout == "5"


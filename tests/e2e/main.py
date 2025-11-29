import subprocess
import os
from dataclasses import dataclass

@dataclass
class ProcessResult:
    return_code: int
    stdout:      str
    stderr:      str

def run_compiler(input_file: str = "") -> ProcessResult:
    """
    Runs the IFJ25 compiler executable against a given input file.
    """

    # get the directory where this python script resides
    base_dir = os.path.dirname(os.path.abspath(__file__))

    # resolve the absolute path to the compiler executable (handles ../.. correctly)
    compiler_path = os.path.abspath(os.path.join(base_dir, "../../build/IFJ25_compiler"))

    if not os.path.isabs(input_file):
        input_file = os.path.abspath(os.path.join(base_dir, "../wren_scripts/", input_file))

    # check if the compiler executable exists
    if not os.path.exists(compiler_path):
        raise FileNotFoundError(f"Compiler executable not found at: {compiler_path}")

    if not os.path.exists(input_file):
        raise FileNotFoundError(f"Input file not found at: {input_file}")

    # execute the compiler
    try:
        # open the file and pass the file object to stdin
        with open(input_file, "r") as f_in:
            process = subprocess.run(
                [compiler_path],
                stdin=f_in, # performs the redirection ( ./compiler < file )
                capture_output=True,
                text=True,
                check=False
            )

        # return Structured Data
        return ProcessResult(
            return_code=process.returncode,
            stdout=process.stdout.strip(),
            stderr=process.stderr.strip()
        )

    except OSError as e:
        # handle cases where the process fails to start (e.g., not executable)
        return ProcessResult(
            return_code=-1,
            stdout="",
            stderr=f"Execution failed: {str(e)}"
        )


def run_with_interpret(output_text: str = "", inputs: list[str] = []):
    # save output to file
    save_to_output_file(output_text)

    # get the directory where interpret is
    base_dir = os.path.dirname(os.path.abspath(__file__))
    interpreter_binary_path = "../ifj_code_interpret"
    interpret_path = os.path.abspath(os.path.join(base_dir, interpreter_binary_path))

    code_file_path = os.path.join(base_dir, "output.ifj")

    input_str = "\n".join(inputs) + "\n" if inputs else ""

    if not os.path.exists(interpret_path):
        return ProcessResult(
            return_code=-1,
            stdout="",
            stderr=f"Interpreter executable not found at: {interpret_path}"
        )

    try:
        process = subprocess.run(
            [interpret_path, code_file_path],
            input=input_str,
            capture_output=True,
            text=True,
            check=False
        )

        return ProcessResult(
            return_code=process.returncode,
            stdout=process.stdout,
            stderr=process.stderr
        )

    except OSError as e:
        return ProcessResult(
            return_code=-1,
            stdout="",
            stderr=f"Execution failed: {str(e)}"
        )

def save_to_output_file(output_text: str = ""):
    """
    Saves the output of the compiler to a file "output.ifj"
    """

    # find the directory where this python script resides
    base_dir = os.path.dirname(os.path.abspath(__file__))
    # create the path to the output file
    file_path = os.path.join(base_dir, "output.ifj")

    # write the output text to the file
    try:
        with open(file_path, "w", encoding="utf-8") as f:
            f.write(output_text)
    except OSError as e:
        print(f"error during write to {file_path}: {e}")
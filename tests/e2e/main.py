import subprocess, os

def run_compiler(arg:str = ""):
    app_location: str = "../../build/"
    app_name:str = "IFJ25_compiler"
    tests_path = os.path.abspath(os.path.dirname(__file__)) + "/"

    result = subprocess.run([f"{tests_path}{app_location}{app_name}", arg], capture_output=True, text=True)
    return [result.returncode, result.stdout, result.stderr]
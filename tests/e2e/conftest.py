import pytest
import os
import shutil
import subprocess
import sys


@pytest.fixture(scope="session", autouse=True)
def global_setup_teardown():
    # --- SETUP (before all tests) ---
    print("\n[Setup] Preparing test environment...")

    # build compiler binary from CMakeLists.txt
    tests_dir = os.path.dirname(os.path.abspath(__file__))
    project_root = os.path.abspath(os.path.join(tests_dir, "../../"))
    build_dir = os.path.join(project_root, "cmake-build-debug")

    print(f"[Setup] Project root: {project_root}")
    print(f"[Setup] Build dir: {build_dir}")

    os.makedirs(build_dir, exist_ok=True)

    try:
        # run: cmake -S . -B cmake-build-debug
        print("[Setup] Configuring project with CMake...")
        subprocess.check_call(
            ["cmake", "-S", ".", "-B", "cmake-build-debug"],
            cwd=project_root,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.STDOUT
        )

        # run: cmake --build cmake-build-debug --target IFJ25_compiler
        print("[Setup] Compiling IFJ25_compiler...")
        subprocess.check_call(
            ["cmake", "--build", "cmake-build-debug", "--target", "IFJ25_compiler"],
            cwd=project_root
        )

        print("[Setup] Compilation successful.\n")

    except subprocess.CalledProcessError as e:
        print(f"\n[Setup] ERROR: Compilation failed (code {e.returncode})!", file=sys.stderr)
        pytest.exit("Compilation failed. No tests will be run.")

    except FileNotFoundError:
        print(f"\n[Setup] ERROR: command 'cmake' not found!", file=sys.stderr)
        pytest.exit("CMake not found.")


    yield  # waits for all tests to finish


    # --- TEARDOWN (after all tests finish) ---
    print("\n[Teardown] Cleaning up...")

    base_dir = os.path.dirname(os.path.abspath(__file__))
    output = os.path.abspath(os.path.join(base_dir, "./output.ifj"))

    if os.path.exists(output):
        os.remove(output)
"""Compile the production driver against a simulated transport; never touches hardware."""
import os
from pathlib import Path
import shutil
import subprocess

root = Path(__file__).resolve().parents[1]
compiler = shutil.which("g++")
if not compiler:
    raise SystemExit("g++ is required to run the host transport tests")
output = root / ".pio" / "native-tests"
output.mkdir(parents=True, exist_ok=True)
executable = output / ("test_b98.exe" if os.name == "nt" else "test_b98")
sources = [p for p in (root / "src").glob("*.cpp") if p.name != "hV_HAL_Peripherals.cpp"]
command = [compiler, "-std=c++11", "-O1", "-DBOARD_HAS_PSRAM", "-Wno-cpp",
           "-I" + str(root / "tests" / "native"), "-I" + str(root / "src"),
           *map(str, sources), str(root / "tests" / "native" / "test_b98.cpp"), "-o", str(executable)]
subprocess.run(command, check=True, cwd=root)
subprocess.run([str(executable)], check=True, cwd=root)

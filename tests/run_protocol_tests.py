"""Extract the protocol header from the patch and run its standalone C++ tests."""

import argparse
import os
from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
HEADER = "src/core/hle/service/ir/ir_bridge_protocol.h"


def extract_header(patch: str) -> str:
    marker = f"diff --git a/{HEADER} b/{HEADER}\n"
    if patch.count(marker) != 1:
        raise ValueError("Expected exactly one protocol header in the patch")
    section = patch.split(marker, 1)[1].split("\ndiff --git ", 1)[0]
    if "--- /dev/null\n" not in section:
        raise ValueError("Protocol header must be a new file")
    lines = section.splitlines()
    start = next(i for i, line in enumerate(lines) if line.startswith("@@ "))
    body = lines[start + 1 :]
    if not body or any(not line.startswith("+") for line in body):
        raise ValueError("Unexpected protocol header patch format")
    return "\n".join(line[1:] for line in body) + "\n"


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", nargs="+", default=[os.environ.get("CXX", "c++")])
    args = parser.parse_args()
    header = extract_header((ROOT / "azahar-ir-bridge.patch").read_text(encoding="utf-8"))
    with tempfile.TemporaryDirectory(prefix="ir-bridge-tests-") as directory:
        temp = Path(directory)
        (temp / "ir_bridge_protocol.h").write_text(header, encoding="utf-8", newline="\n")
        executable = temp / ("protocol-tests.exe" if os.name == "nt" else "protocol-tests")
        subprocess.run(
            [*args.compiler, "-std=c++20", "-Wall", "-Wextra", "-pedantic", "-I", str(temp),
             str(ROOT / "tests" / "ir_bridge_protocol_test.cpp"), "-o", str(executable)],
            check=True,
        )
        subprocess.run([str(executable)], check=True)


if __name__ == "__main__":
    main()

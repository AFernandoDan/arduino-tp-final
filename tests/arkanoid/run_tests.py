"""Compila y ejecuta las pruebas de logica de Arkanoid en la computadora."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--compiler", default=os.environ.get("CXX", "g++"),
        help="Ruta a g++, clang++ o zig (por defecto CXX o g++)",
    )
    args = parser.parse_args()
    test_dir = Path(__file__).resolve().parent
    project = test_dir.parents[1]
    compiler = Path(args.compiler)
    command = [str(compiler)]
    if compiler.stem.lower() == "zig":
        command.append("c++")

    with tempfile.TemporaryDirectory(prefix="arkanoid-tests-") as temp:
        try:
            for name, source in (("niveles", "niveles.cpp"), ("pelota", "pelota.cpp"),
                                 ("poderes", "poderes.cpp")):
                executable = Path(temp) / (f"test_{name}.exe" if os.name == "nt" else f"test_{name}")
                compile_command = command + [
                    "-std=c++11", "-Wall", "-Wextra", "-Werror",
                    "-I", str(test_dir / "support"), "-I", str(project / "arkanoid"),
                    str(test_dir / f"test_{name}.cpp"), str(project / "arkanoid" / source),
                    "-o", str(executable),
                ]
                subprocess.run(compile_command, check=True)
                subprocess.run([str(executable)], check=True)
        except FileNotFoundError as error:
            parser.exit(1, f"No se encontro el compilador: {error.filename}\n")
        except subprocess.CalledProcessError as error:
            parser.exit(error.returncode, "La compilacion o las pruebas fallaron.\n")


if __name__ == "__main__":
    main()

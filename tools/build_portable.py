import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


def build_portable(qt_dir, mingw_dir):
    root = Path(__file__).resolve().parent.parent
    qt_bin, mingw_bin = qt_dir / "bin", mingw_dir / "bin"
    system_root = Path(os.environ["SystemRoot"])
    env = dict(os.environ, PATH=os.pathsep.join(map(str, (
        qt_bin, mingw_bin, system_root / "System32", system_root,
    ))))
    output = root / "build" / "portable"
    output.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory(prefix="package-", dir=output) as temp:
        work = Path(temp)

        def run(*command):
            subprocess.run(command, cwd=work, env=env, check=True)

        run(qt_bin / "qmake.exe", root / "coursework.pro",
            "CONFIG+=release", "CONFIG-=debug_and_release")
        # Limit the concurrent C++ compiles to fit ordinary developer machines.
        run(mingw_bin / "mingw32-make.exe", "-s", "-j4")

        payload = work / "payload"
        payload.mkdir()
        application = payload / "coursework-qt.exe"
        shutil.copy2(work / application.name, application)
        run(qt_bin / "windeployqt.exe", "--release", "--no-translations", application)

        shutil.copy2(root / "app.ico", work / "app.ico")
        assets = ['1 ICON "app.ico"']
        entries = ["constexpr EmbeddedFile embeddedFiles[] = {"]
        for resource_id, file in enumerate(sorted(payload.rglob("*")), start=100):
            if not file.is_file():
                continue
            assets.append(f"{resource_id} RCDATA {json.dumps(file.relative_to(work).as_posix())}")
            name = json.dumps(file.relative_to(payload).as_posix())
            entries.append(f"    {{{resource_id}, L{name}}},")
        entries.append("};")
        (work / "portable.rc").write_text("\n".join(assets) + "\n", encoding="ascii")
        (work / "portable_files.h").write_text("\n".join(entries) + "\n", encoding="ascii")

        run(mingw_bin / "windres.exe", "--codepage=65001", "portable.rc", "portable.o")
        run(mingw_bin / "g++.exe", "-std=c++17", "-O2", "-static", "-municode", "-mwindows",
            "-I.", root / "tools" / "portable_launcher.cpp", "portable.o", "-lole32",
            "-o", "coursework-qt-portable.exe")
        destination = output / "coursework-qt-portable.exe"
        (work / destination.name).replace(destination)

    print(destination)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Build a single Windows executable with Qt.")
    parser.add_argument("qt_dir", type=Path, help="Qt MinGW kit directory")
    parser.add_argument("mingw_dir", type=Path, help="Matching MinGW compiler directory")
    args = parser.parse_args()
    build_portable(args.qt_dir.resolve(), args.mingw_dir.resolve())

"""Воспроизвести проверки на macOS с Clang. Существующую рабочую копию не переключает."""
import os
import re
import shutil
import statistics
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
os.chdir(ROOT)
BUILD = Path("build-evidence")
LOGS = BUILD / "logs"
LOGS.mkdir(parents=True, exist_ok=True)
clang = ["clang++", "-std=c++17"]
san = ["-O1", "-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
       "-fno-omit-frame-pointer"]


def run(cmd, stdin=None, status=0, **env):
    result = subprocess.run(list(map(str, cmd)), input=stdin, encoding="utf-8",
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            env=dict(os.environ, **env))
    if result.returncode != status:
        raise RuntimeError(f"{cmd}\n{result.stdout}\nexit={result.returncode}")
    return result.stdout


def record(name, data):
    (LOGS / name).write_text(data, encoding="utf-8")
    print(name, flush=True)


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def snapshot(n):
    tag = f"practice-{n}"
    src = BUILD / tag
    src.mkdir(exist_ok=True)
    names = ["src/arsenal.cpp"]
    if n >= 3:
        names += ["src/weapon.cpp", "src/weapon.hpp", "tests/check.hpp", "tests/weapon_test.cpp"]
    for path in names:
        if (ROOT / ".git").exists():
            text = run(["git", "show", f"{tag}:{path}"])
        else:
            text = (ROOT / "stages" / tag / path).read_text(encoding="utf-8")
        (src / Path(path).name).write_text(text, encoding="utf-8")
    return src


def executable(src, name, files, flags):
    target = src / name
    run(clang + flags + ["-I", src] + [src / f for f in files] + ["-o", target])
    return target


def history():
    stages = {i: snapshot(i) for i in [1, 2, 3, 5]}
    tools = {}
    for n, folder in stages.items():
        tools[n] = executable(folder, "arsenal", ["arsenal.cpp"] +
                              (["weapon.cpp"] if n > 2 else []), ["-O2"])
    cases = [
        ('weapon "Импульс" 1 1 0.18', "Импульс | 1 x 1 | 0.18 с"),
        ('  weapon   "Луч 2"   3  2  0.25  ', "Луч 2 | 3 x 2 | 0.25 с"),
        ('weapon "Два  слова" 2 5 0.5', "Два  слова | 2 x 5 | 0.5 с"),
        ('weapon "Мин" 1 1 0.05', "Мин | 1 x 1 | 0.05 с"),
        ('weapon "Макс" 9 100 5', "Макс | 9 x 100 | 5 с"),
        ('weapon "S" 4 7 5e-1', "S | 4 x 7 | 0.5 с"),
        (r'weapon "A\"B" 2 10 0.3', 'A"B | 2 x 10 | 0.3 с'),
    ]
    text = "\n".join(line for line, _ in cases) + "\n"
    expected = "".join(out + "\n" for _, out in cases)
    log = "INPUT\n" + text
    for n, tool in tools.items():
        actual = run([tool], text)
        require(actual == expected, actual)
        log += f"\npractice-{n}: 7/7 OK\n{actual}"
        if n <= 2:
            require(run([tool], "") == "", "empty stdin")
            log += "EOF: exit 0, stdout empty\n"
    log += "\nRefactoring: identical output for 7 records and empty input.\n"
    for function in ["parseWeapon", "printWeapon", "main"]:
        body = (stages[2] / "arsenal.cpp").read_text(encoding="utf-8")
        match = re.search(r"^\w+ " + function + r"\(.*?^\}", body, re.M | re.S)
        lines = len(match.group().splitlines())
        require(lines <= 10, function)
        log += f"{function}: {lines} lines including braces\n"
    record("01-02-history.txt", log)
    bad = ['weapon "A" 1 1.5', 'weapon "A" 1+2 0.3', 'weapon "A" 1 2+0.3']
    diagnostics = ""
    for line in bad:
        before = run([tools[3]], line + "\n")
        after = run([tools[5]], line + "\n", 1)
        require("некорректное число" in after, after)
        diagnostics += f"{line}\npractice-3 (exit 0): {before}practice-5 (exit 1): {after}\n"
    record("03-05-regression.txt", diagnostics)
    return stages


def analysis(stages):
    log = run(["clang++", "--version"])
    for n in (3, 5):
        src = stages[n]
        files = [src / f for f in ("arsenal.cpp", "weapon.cpp", "weapon_test.cpp")]
        cmd = clang + ["--analyze", "-Xanalyzer", "-analyzer-output=text", "-I", src] + files
        diagnostics = run(cmd)
        log += "\n" + " ".join(map(str, cmd)) + "\n" + (diagnostics or "No diagnostics.\n")
        test = executable(src, "test-san", ["weapon.cpp", "weapon_test.cpp"], san)
        log += f"practice-{n} ASan + UBSan: " + run([test]) + "exit 0\n"
    record("05-analysis.txt", log)
    for name, flags in [("san", san), ("coverage", ["-O0", "-fprofile-instr-generate",
                                                        "-fcoverage-mapping"])]:
        path = BUILD / name
        run(["cmake", "-S", ".", "-B", path, "-DBUILD_GAME=OFF",
             "-DCMAKE_CXX_COMPILER=clang++", "-DCMAKE_CXX_FLAGS=" + " ".join(flags)])
        run(["cmake", "--build", path, "--parallel", "4"])
        env = {}
        if name == "coverage":
            raw = path / "raw"
            raw.mkdir(exist_ok=True)
            for stale in raw.glob("*.profraw"):
                stale.unlink()
            env["LLVM_PROFILE_FILE"] = str(raw.absolute() / "%p-%m.profraw")
        log = run(["ctest", "--test-dir", path, "--no-tests=error", "--output-on-failure"], **env)
        record("05-" + name + "-tests.txt", log)
    profile = path / "tests.profdata"
    run(["xcrun", "llvm-profdata", "merge", "-sparse", *raw.glob("*.profraw"), "-o", profile])
    cmd = ["xcrun", "llvm-cov", "report", path / "defense_test", "-instr-profile", profile]
    for binary in ["weapon_test", "game_test", "combat_test", "arsenal"]:
        cmd.extend(["-object", path / binary])
    files = ["src/weapon.cpp", "src/arsenal.cpp", "src/game.cpp", "src/combat.cpp"]
    record("05-coverage.txt", run(cmd + files))
    cmd[2] = "show"
    record("05-lines.txt", run(cmd + ["-show-branches=count"] + files))


def profile(stages):
    programs = {}
    report = ""
    for n in (3, 5):
        src = stages[n]
        base = clang + ["-I", src, "tests/profile.cpp", src / "weapon.cpp"]
        programs[n] = src / "time"
        run(base + ["-O2", "-o", programs[n]])
        run(base + ["-O1", "-fprofile-instr-generate", "-o", src / "profile"])
        run([src / "profile"], LLVM_PROFILE_FILE=str(src / "run.profraw"))
        run(["xcrun", "llvm-profdata", "merge", src / "run.profraw", "-o", src / "run.profdata"])
        info = run(["xcrun", "llvm-profdata", "show", "--all-functions", "--counts", src / "run.profdata"])
        record(f"05-profile-{n}.txt", info)
        run([programs[n]])
    scores = {3: [], 5: []}
    for i in range(7):
        for n in ([3, 5] if i % 2 == 0 else [5, 3]):
            scores[n].append(float(run([programs[n]]).split()[0]))
    for n, times in scores.items():
        report += f"practice-{n}: {times}\nmedian: {statistics.median(times)} ms\n"
    record("05-timing.txt", report)
    if shutil.which("doxygen"):
        config = Path("Doxyfile").read_text(encoding="utf-8")
        output = run(["doxygen", "-"], config + "\nOUTPUT_DIRECTORY = build-evidence/docs\n")
        require((BUILD / "docs/html/index.html").is_file(), "Doxygen index missing")
        record("05-doxygen.txt", run(["doxygen", "--version"]) + output + "OK docs/html/index.html\n")


if __name__ == "__main__":
    snapshots = history()
    analysis(snapshots)
    profile(snapshots)
    print("OK", LOGS)

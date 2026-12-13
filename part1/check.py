import re
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory


def main(binary):
    sizes = {}
    for line in subprocess.check_output(["readelf", "-Ws", binary], text=True).splitlines():
        fields = line.split()
        if len(fields) == 8 and fields[3] == "OBJECT":
            sizes[fields[7]] = int(fields[2])

    cases = [0, 0xffffffff, 0xaaaaaaaa, 0x55555555, 0xdeadbeef]
    cases += [1 << i for i in range(32)]
    cases += [0xffffffff ^ (1 << i) for i in range(32)]
    types = {1: "unsigned char", 2: "unsigned short", 4: "unsigned int",
             8: "unsigned long long"}
    commands = ["set confirm off", "set pagination off", "set disable-randomization off",
                "break _start", "break done"]
    for value in cases:
        commands += ["run", f"set {{{types[sizes['input']]}}} &input = {value}", "continue"]
        read = [f"*({types[sizes[name]]} *) &{name}" for name in ("res_base", "res_mod", "ok")]
        commands.append(r'printf "CHECK %u %u %u\n", ' + ", ".join(read))

    with TemporaryDirectory() as directory:
        script = Path(directory) / "check.gdb"
        script.write_text("\n".join(commands) + "\n")
        result = subprocess.run(["gdb", "-nx", "-q", "-batch", "-x", str(script), binary],
                                text=True, capture_output=True, timeout=90)
    if result.returncode:
        sys.exit(result.stderr)
    actual = [tuple(map(int, row)) for row in re.findall(r"^CHECK (\d+) (\d+) (\d+)$",
                                                       result.stdout, re.M)]
    expected = [(bin(value).count("1"), bin(value).count("1"), 1) for value in cases]
    if actual != expected:
        sys.exit(f"Проверка не прошла: проверено {len(actual)} из {len(cases)} входов\n"
                 f"Получено: {actual}\nОжидалось: {expected}")
    print(f"OK: {len(cases)} входов проверены через GDB")


if __name__ == "__main__":
    main(sys.argv[1])

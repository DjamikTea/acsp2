import subprocess
import sys


def run(*args, stdin=None, error=False):
    p = subprocess.run([sys.argv[1], *args], input=stdin, text=True,
                       capture_output=True, timeout=5)
    assert (p.returncode > 0 and p.stderr) if error else p.returncode == 0, p
    return p.stdout


rotated = "rotated:\n7 4 1 \n8 5 2 \n9 6 3 \n"
assert run("--input", "file", "--arg", "src/sample.txt").endswith(rotated)
assert run("--input", "console", stdin="3\n1 2 3\n4 5 6\n7 8 9\n").endswith(rotated)
assert run("--input", "rng", "--arg", "3", "--min", "-9", "--max", "9", "--seed", "1"
           ).endswith("rotated:\n-7 4 0 \n-9 5 -1 \n-1 4 5 \n")
assert run("--input", "rng", "--arg", "0") == "rotated:\n"
for op, value in (("trace", 15), ("sum", 45), ("max", 9)):
    assert run("--input", "file", "--arg", "src/sample.txt", "--op", op).endswith(
        f"{op} = {value}\n")
run("--input", "file", error=True)
run("--input", "console", stdin="2\n1 2\n", error=True)
run("--arg", "2147483648", error=True)
print("OK: все источники данных, четыре операции и ошибки ввода")

import subprocess
import sys


def run(binary, *args, error=False):
    p = subprocess.run([binary, *args], text=True, capture_output=True, timeout=5)
    if error:
        assert p.returncode > 0 and p.stderr, (args, p)
    else:
        assert p.returncode == 0, (args, p)
    return p.stdout


def test(binary):
    expected = "seed = 1\nbefore:\n0 -1 5\n4 5 4\n-7 -9 -1\nafter:\n"
    expected += "-7 4 0\n-9 5 -1\n-1 4 5\nmoved = 8\n"
    for impl in ("asm", "inline", "ref"):
        assert run(binary, "3", "--seed", "1", "--impl", impl) == expected
        assert run(binary, "0", "--seed", "0", "--quiet", "--impl", impl) == (
            "seed = 0\nmoved = 0\n")
    for boundary in ("-2147483648", "2147483647"):
        output = run(binary, "1", "--min", boundary, "--max", boundary, "--seed", "7")
        assert output == f"seed = 7\nbefore:\n{boundary}\nafter:\n{boundary}\nmoved = 0\n"
    for args in ((), ("-1",), ("foo",), ("1", "--nope"), ("2", "--cols", "0"),
                 ("0", "--cols", "2"), ("1", "--min", "5", "--max", "4"),
                 ("1", "--seed", "-1"), ("2147483648", "--quiet")):
        run(binary, *args, error=True)
    print(f"OK: CLI of {binary}")


for executable in sys.argv[1:]:
    test(executable)

"""The private PIN and Wi-Fi file: refused until filled in, never in git, never printed."""
import importlib.util
import os
import pathlib
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location("cube_secrets", ROOT / "tools" / "cube_secrets.py")
secrets = importlib.util.module_from_spec(spec)
spec.loader.exec_module(secrets)

GOOD_PIN, GOOD_WIFI = "407193", 'dusty "camel" \\ 100% #1 ??/ ok'


def read(text):
    with tempfile.TemporaryDirectory() as folder:
        path = os.path.join(folder, "s.ini")
        pathlib.Path(path).write_text(text, encoding="utf-8")
        return secrets.read_secrets(path)


def refused(pin, wifi):
    try:
        read(f"owner_pin = {pin}\nwifi_password = {wifi}\n")
    except secrets.SecretsError as error:
        for value in (pin, wifi):
            assert len(value) < 5 or value not in str(error), "an error message shows a value"
        return True
    return False


assert read(f"# note\nowner_pin = {GOOD_PIN}\nwifi_password = {GOOD_WIFI}\n") == (GOOD_PIN, GOOD_WIFI)
for pin in ("<put pin here>", "", "12345", "1234567", "40719a", "٤٠٧١٩٣", "111111", "123456", "987654", "890123"):
    assert refused(pin, GOOD_WIFI), pin
for wifi in ("<put wifi PW here>", "", "short", "x" * 64, "curly “quotes” here"):
    assert refused(GOOD_PIN, wifi), wifi
try:
    read("owner_pin 407193\n")
    raise AssertionError("a broken line was accepted")
except secrets.SecretsError as error:
    assert "407193" not in str(error) and error.__cause__ is None

# The header gives C++ exactly the same password back.
with tempfile.TemporaryDirectory() as folder:
    header = os.path.join(folder, "private", "CubeSecrets.h")
    secrets.write_private(header, secrets.header_text(GOOD_PIN, GOOD_WIFI))
    assert os.stat(header).st_mode & 0o77 == 0
    source, program = os.path.join(folder, "t.cpp"), os.path.join(folder, "t")
    pathlib.Path(source).write_text(
        f'#include "{header}"\n#include <cstdio>\nint main(){{std::puts(CUBINA_OWNER_PIN);std::puts(CUBINA_WIFI_PASSWORD);}}\n')
    subprocess.run([os.environ.get("CXX", "g++"), "-std=c++11", source, "-o", program], check=True)
    out = subprocess.run([program], check=True, capture_output=True, text=True).stdout
    assert out == GOOD_PIN + "\n" + GOOD_WIFI + "\n"

if (ROOT / ".git").exists():
    private = ["render-board/cube_secrets.ini", "render-board/.pio/build/esp32dev_remote/private/CubeSecrets.h"]
    ignored = subprocess.run(["git", "check-ignore", *private], cwd=ROOT, capture_output=True, text=True).stdout.split()
    assert ignored == private, "git must ignore the private files"
    assert not subprocess.run(["git", "ls-files", *private], cwd=ROOT, capture_output=True, text=True).stdout
print("Private PIN and Wi-Fi file checks passed")

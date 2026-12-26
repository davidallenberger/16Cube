"""Owner PIN and Wi-Fi password for the remote builds (owner, 2026-12-23).

They live in render-board/cube_secrets.ini, which git ignores. This script
turns them into a header inside the ignored build folder. They are never build
flags: VS Code copies those into .vscode/c_cpp_properties.json, which git
tracks. Nothing here prints a value.

No file, or one still holding the <put ... here> prompts: no build.
CUBINA_SECRETS_FILE names another file for a test build; it cannot be uploaded.
"""

import configparser
import os
import re


class SecretsError(Exception):
    pass


def read_secrets(path):
    if not os.path.isfile(path):
        raise SecretsError("missing " + path)
    parser = configparser.ConfigParser(interpolation=None)
    try:
        with open(path, encoding="utf-8-sig") as f:
            parser.read_string("[cube]\n" + f.read())
    except (configparser.Error, UnicodeError):
        # Never the parser's own message: it quotes the line.
        raise SecretsError("cannot read %s; each line is name = value" % path) from None
    pin = parser["cube"].get("owner_pin", "").strip()
    password = parser["cube"].get("wifi_password", "").strip()
    if not pin or "<" in pin:
        raise SecretsError("owner_pin is not filled in yet in " + path)
    if not re.fullmatch(r"[0-9]{6}", pin):
        raise SecretsError("owner_pin must be exactly 6 digits, 0 to 9")
    steps = {(int(b) - int(a)) % 10 for a, b in zip(pin, pin[1:])}
    if len(steps) == 1 and steps <= {0, 1, 9}:
        raise SecretsError("owner_pin is too easy (all the same, or counting)")
    if not password or password.startswith("<put"):
        raise SecretsError("wifi_password is not filled in yet in " + path)
    if not re.fullmatch(r"[ -~]{12,63}", password):
        raise SecretsError("wifi_password must be 12 to 63 plain characters "
                           "(no accents, emoji or curly quotes)")
    return pin, password


def header_text(pin, password):
    quoted = password.replace("\\", "\\\\").replace('"', '\\"').replace("?", "\\?")
    return ("#pragma once\n// Made by tools/cube_secrets.py. Private: never copy or commit.\n"
            '#define CUBINA_OWNER_PIN "%s"\n#define CUBINA_WIFI_PASSWORD "%s"\n' % (pin, quoted))


def write_private(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if os.path.isfile(path):
        with open(path) as f:
            if f.read() == text:
                return
        os.remove(path)
    with os.fdopen(os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), "w") as f:
        f.write(text)


def configure(env, targets):
    from SCons.Errors import UserError
    other = os.environ.get("CUBINA_SECRETS_FILE")
    if other and any("upload" in str(t) for t in targets):
        raise UserError("CUBINA_SECRETS_FILE is for test builds only; it cannot be uploaded")
    try:
        pin, password = read_secrets(
            other or os.path.join(env.subst("$PROJECT_DIR"), "cube_secrets.ini"))
    except SecretsError as error:
        raise UserError("Owner PIN and Wi-Fi password: %s" % error) from None
    folder = os.path.join(env.subst("$BUILD_DIR"), "private")
    write_private(os.path.join(folder, "CubeSecrets.h"), header_text(pin, password))
    env.Append(CPPPATH=[folder])
    print("Owner PIN and Wi-Fi password: ready")


if "Import" in globals():  # run by PlatformIO, not by the test
    Import("env")  # noqa: F821
    configure(env, COMMAND_LINE_TARGETS)  # noqa: F821

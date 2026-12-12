"""Resolve the upload serial device at upload time, never by guessing.

Desktop envs: a fixed USB hub socket (custom_usb_upload_location) holding a
CP2102 (10C4:EA60). BurnCube env: no socket; the board's USB-serial chip
(custom_usb_vid_pid) on any port. Either way exactly one match is required.
"""

from SCons.Errors import UserError
from serial.tools.list_ports import comports

Import("env")

CP2102 = "10C4:EA60"


def _option(name, default=""):
    return (env.GetProjectOption(name, default) or "").strip()


def _parse_vid_pid(text):
    try:
        vid, pid = text.split(":")
        return int(vid, 16), int(pid, 16)
    except ValueError:
        raise UserError(
            f"custom_usb_vid_pid must look like 10C4:EA60, got '{text}'. "
            "Plug the board in and read its VID:PID from 'pio device list'.")


def select_upload_port(target, source, env, for_signature):
    # Resolve when esptool's command is expanded, in the uploader's environment.
    # A literal placeholder in platformio.ini prevents automatic port guessing.
    location = _option("custom_usb_upload_location")
    vid_pid_text = _option("custom_usb_vid_pid", CP2102)
    vid_pid = _parse_vid_pid(vid_pid_text)
    matches = [
        port.device
        for port in comports()
        if (port.vid, port.pid) == vid_pid
        and (not location or port.location == location)
    ]
    if len(matches) != 1:
        where = f"USB location {location}" if location else "any USB port"
        raise UserError(
            f"Expected one {vid_pid_text} device at {where}, found {len(matches)}"
            f"{': ' + ', '.join(matches) if matches else ''}. "
            "Check 'pio device list' (and the hub socket for desktop boards).")

    return matches[0]


env.Replace(UPLOAD_PORT=select_upload_port)


def check_upload_port(target, source, env):
    # Expand the real uploader command without opening the serial device.
    print(env.subst("$UPLOADCMD", target=target, source=source))


env.AddCustomTarget("check_upload_port", None, check_upload_port,
                    title="Check Upload Port")

#!/usr/bin/env python3
"""Flash a CH32X035 NEMA8 over USB ISP without pressing BOOT."""

import argparse
import json
from pathlib import Path
import subprocess
import time

import serial
from serial.tools import list_ports


def isp_info(tool):
    return subprocess.run([tool, "info"], capture_output=True, text=True, timeout=5)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("--wchisp", default="wchisp")
    args = parser.parse_args()
    if not args.image.is_file():
        parser.error("firmware image does not exist")

    ports = [info.device for info in list_ports.comports()
             if (info.vid, info.pid) == (0x1209, 0xD035)]
    if len(ports) != 1:
        parser.error("connect exactly one NEMA8 by DATA and release its serial port")
    if isp_info(args.wchisp).returncode == 0:
        parser.error("disconnect the other WCH ISP device before updating")

    with serial.Serial(ports[0], 115200, timeout=0.20, write_timeout=1, exclusive=True) as port:
        port.reset_input_buffer()
        port.write(b'{"cmd":"bootloader","id":1}\n')
        deadline = time.monotonic() + 2
        while time.monotonic() < deadline:
            try:
                raw = port.readline()
            except serial.SerialException:
                # macOS may remove the CDC node before a final read completes.
                # Flash only if the previously absent ROM device now appears.
                break
            try:
                reply = json.loads(raw)
            except (UnicodeDecodeError, json.JSONDecodeError):
                continue
            if isinstance(reply, dict) and reply.get("type") == "ack" and reply.get("id") == 1:
                if not reply.get("ok"):
                    parser.error(reply.get("error", "bootloader request failed"))
                break
        else:
            parser.error("NEMA8 did not acknowledge software BOOT. Older firmware requires the BOOT button.")

    deadline = time.monotonic() + 10
    while time.monotonic() < deadline:
        probe = isp_info(args.wchisp)
        if probe.returncode == 0:
            if "CH32X035F8U6" not in probe.stdout + probe.stderr:
                parser.error("the WCH device is not a CH32X035F8U6")
            break
        time.sleep(0.25)
    else:
        parser.error("the WCH USB bootloader did not enumerate")

    subprocess.run([args.wchisp, "flash", str(args.image)], check=True)


if __name__ == "__main__":
    main()

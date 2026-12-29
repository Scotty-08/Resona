"""Capture UART output without asserting DTR/RTS; optionally pulse board reset."""
import argparse
from pathlib import Path
import time

import serial

parser = argparse.ArgumentParser()
parser.add_argument("--port", required=True)
parser.add_argument("--seconds", type=float, default=16)
parser.add_argument("--output", type=Path, required=True)
parser.add_argument("--reset", action="store_true")
args = parser.parse_args()

port = serial.Serial(port=None, baudrate=115200, timeout=0.2)
port.dtr = False
port.rts = False
port.port = args.port
args.output.parent.mkdir(parents=True, exist_ok=True)
port.open()
try:
    if args.reset:
        port.rts = True
        time.sleep(0.1)
        port.rts = False
    deadline = time.monotonic() + args.seconds
    with args.output.open("wb") as output:
        while time.monotonic() < deadline:
            chunk = port.read(port.in_waiting or 1)
            if chunk:
                output.write(chunk)
                print(chunk.decode("utf-8", errors="replace"), end="", flush=True)
finally:
    port.close()

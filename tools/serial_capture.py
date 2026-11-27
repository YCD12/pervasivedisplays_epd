"""Capture UART diagnostics, optionally resetting the ESP32 or sending a command."""
import argparse
from pathlib import Path
import sys
import time

import serial

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--port", required=True)
parser.add_argument("--baud", type=int, default=115200)
parser.add_argument("--seconds", type=float, default=20)
parser.add_argument("--reset", action="store_true")
parser.add_argument("--send", default="")
parser.add_argument("--until", default="", help="Stop after this text appears in received output")
parser.add_argument("--log", type=Path, required=True)
args = parser.parse_args()
args.log.parent.mkdir(parents=True, exist_ok=True)

uart = serial.Serial(port=None, baudrate=args.baud, timeout=0.2)
uart.dtr = False
uart.rts = False
uart.port = args.port
uart.open()
try:
    uart.reset_input_buffer()
    if args.reset:
        uart.rts = True
        time.sleep(0.1)
        uart.rts = False
    if args.send:
        time.sleep(0.3)
        uart.write(args.send.encode("ascii"))
        uart.flush()
    deadline = time.monotonic() + args.seconds
    stopMarker = args.until.encode("utf-8")
    recent = b""
    with args.log.open("wb") as output:
        while time.monotonic() < deadline:
            chunk = uart.read(max(1, uart.in_waiting))
            if chunk:
                output.write(chunk)
                output.flush()
                sys.stdout.write(chunk.decode("utf-8", errors="replace"))
                sys.stdout.flush()
                if stopMarker:
                    recent = (recent + chunk)[-max(4096, len(stopMarker)):]
                    if stopMarker in recent:
                        break
finally:
    uart.close()

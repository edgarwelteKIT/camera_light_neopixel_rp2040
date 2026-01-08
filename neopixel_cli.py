#!/usr/bin/env python3
"""
NeoPixel Serial Controller (CLI) with brightness

Examples:
  python neopixel_cli.py --port /dev/ttyACM0 on
  python neopixel_cli.py --port /dev/ttyACM0 off
  python neopixel_cli.py --port /dev/ttyACM0 setrgb 234 234 223
  python neopixel_cli.py --port /dev/ttyACM0 brightness 80
"""

import argparse
import sys
import time

try:
    import serial  # pyserial
except ImportError:
    print("Missing dependency: pyserial\nInstall with: pip install pyserial", file=sys.stderr)
    sys.exit(1)


def send_line(ser: serial.Serial, line: str, wait: float = 0.1) -> str:
    """Send a newline-terminated command and read one reply line (if available)."""
    ser.reset_input_buffer()
    ser.write((line.strip() + "\n").encode("utf-8"))
    ser.flush()
    time.sleep(wait)

    if ser.in_waiting:
        return ser.readline().decode("utf-8", errors="replace").strip()
    return ""


def clamp_u8(v: int) -> int:
    return max(0, min(255, v))


def main() -> int:
    parser = argparse.ArgumentParser(description="Control NeoPixel ring via serial commands.")
    parser.add_argument("--port", required=True, help="Serial port, e.g. COM5 or /dev/ttyACM0")
    parser.add_argument("--baud", type=int, default=115200, help="Baud rate (default: 115200)")
    parser.add_argument("--timeout", type=float, default=1.0, help="Serial read timeout seconds (default: 1.0)")

    sub = parser.add_subparsers(dest="cmd", required=True)

    sub.add_parser("on", help="Turn LEDs on (current color)")
    sub.add_parser("off", help="Turn LEDs off")

    p_rgb = sub.add_parser("setrgb", help="Set RGB color (0..255 each)")
    p_rgb.add_argument("r", type=int)
    p_rgb.add_argument("g", type=int)
    p_rgb.add_argument("b", type=int)

    p_bri = sub.add_parser("brightness", help="Set brightness (0..255)")
    p_bri.add_argument("value", type=int)

    args = parser.parse_args()

    # Validate inputs
    if args.cmd == "setrgb":
        for name, v in (("r", args.r), ("g", args.g), ("b", args.b)):
            if not (0 <= v <= 255):
                print(f"Error: {name} must be 0..255", file=sys.stderr)
                return 2

    if args.cmd == "brightness":
        if not (0 <= args.value <= 255):
            print("Error: brightness must be 0..255", file=sys.stderr)
            return 2

    try:
        with serial.Serial(args.port, args.baud, timeout=args.timeout) as ser:
            # Many RP2040 Arduino serial ports reset on open
            time.sleep(1.5)
            ser.reset_input_buffer()

            if args.cmd == "on":
                cmd = "ON"
            elif args.cmd == "off":
                cmd = "OFF"
            elif args.cmd == "setrgb":
                cmd = f"SETRGB({args.r},{args.g},{args.b})"
            else:  # brightness
                b = clamp_u8(args.value)
                cmd = f"SETBRIGHTNESS({b})"

            resp = send_line(ser, cmd)

            print(f"Sent: {cmd}")
            if resp:
                print(f"Recv: {resp}")
            else:
                print("Recv: (no response)")

    except serial.SerialException as e:
        print(f"Serial error: {e}", file=sys.stderr)
        return 1

    return 0


if __name__ == "__main__":
    raise SystemExit(main())

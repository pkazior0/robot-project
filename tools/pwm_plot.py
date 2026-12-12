#!/usr/bin/env python3
"""PWM -> STM32 UART log

Firmware prints lines:  PWM,<duty_permille>,<rpm_left>,<rpm_right>
and at the end:         PWM_DONE

Usage:
  python3 tools/pwm_rpm_plot.py --port /dev/ttyACM0   # read live from the Nucleo
  python3 tools/pwm_rpm_plot.py --file log.txt        # parse a saved log

Output: pwm_rpm.csv and pwm_rpm.png in the current folder.
"""

# open with python3 and docstring

import argparse # command line
import csv      # csv format
import matplotlib   # plots
matplotlib.use("Agg")  # save to file directly
import matplotlib.pyplot as plt #short name

# one line from UART to numbers
def parse_line(line):
    """'PWM,500,149,141' -> (500, 149, 141); anything else -> None."""
    parts = line.strip().split(",")
    if len(parts) != 4 or parts[0] != "PWM":
        return None
    try:
        return int(parts[1]), int(parts[2]), int(parts[3])
    except ValueError:
        return None

# Data source: UART
def lines_from_serial(port, baud):
    import serial
    with serial.Serial(port, baud, timeout=5) as ser:
        print("Waiting for data... press RESET on the Nucleo.")
        while True:
            raw = ser.readline()
            if not raw:
                continue  # timeout, keep waiting
            line = raw.decode(errors="ignore").strip()
            print(line)
            yield line
            if line == "PWM_DONE":
                return

# Data source: file
def lines_from_file(path):
    with open(path, encoding="utf-8", errors="ignore") as f:
        for line in f:
            yield line.strip()

# first rpm > 0, col 1 = left, col 2 = right
def dead_zone(rows, col):
    """First duty at which the wheel turns (rpm > 0)."""
    for row in rows:
        if row[col] > 0:
            return row[0]
    return None

# mutual exclusive = --port or --file, never both
def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    src = ap.add_mutually_exclusive_group(required=True)
    src.add_argument("--port", help="serial port, e.g. /dev/ttyACM0")
    src.add_argument("--file", help="saved UART log")
    ap.add_argument("--baud", type=int, default=115200)
    args = ap.parse_args()

    # if port active = port, if not = file
    lines = lines_from_serial(args.port, args.baud) if args.port else lines_from_file(args.file)

    # data collecting
    rows = []
    for l in lines:
        r = parse_line(l)
        if r is not None:
            rows.append(r)
    if not rows:
        raise SystemExit("No 'PWM,...' lines found.")

    # save to csv
    with open("docs/pwm_rpm.csv", "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["duty_permille", "rpm_left", "rpm_right"])
        w.writerows(rows)

    #plot
    duty_pct = [r[0] / 10 for r in rows]
    fig, ax = plt.subplots(figsize=(8, 5))
    ax.plot(duty_pct, [r[1] for r in rows], "o-", label="left wheel")
    ax.plot(duty_pct, [r[2] for r in rows], "s-", label="right wheel")
    ax.set_xlabel("PWM duty [%]")
    ax.set_ylabel("wheel speed [rpm]")
    ax.set_title("Open loop: PWM -> wheel speed (L298N, 1 kHz, wheels in the air)")
    ax.grid(True, alpha=0.3)
    ax.legend()
    fig.tight_layout()
    fig.savefig("docs/pwm_rpm.png", dpi=150)

    # summary
    print(f"Saved pwm_rpm.csv and pwm_rpm.png ({len(rows)} points)")
    print(f"Dead zone: left starts at {dead_zone(rows, 1)} permille, right at {dead_zone(rows, 2)} permille")

if __name__ == "__main__":
    main()
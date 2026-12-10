# open with python3 and docstring
# board → record_from_serial → docs/kp2.txt → load → parse_line → main plot → docs/pid_step.png
#!/usr/bin/env python3
"""Plot PID step response from the STM32 UART log.

Firmware prints lines:  PID,<time_ms>,<setpoint_rpm>,<measured_rpm>,<duty_permille>

Usage:
  python3 tools/pid_plot.py --port /dev/ttyACM0 --seconds 10 --name kp2
  python3 tools/pid_plot.py --file docs/kp2.txt --file docs/kp4.txt

--port: reads the board for N seconds and saves the raw log to docs/<name>.txt
--file: one or more saved logs, drawn on the same plot for comparison
Output: docs/pid_step.png
"""
import argparse
import time
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

DOCS_DIR = Path(__file__).resolve().parent.parent / "docs"


def parse_line(line):
    """'PID,1234,120,113,384' -> (1234, 120, 113, 384); anything else -> None."""
    parts = line.strip().split(",")
    if len(parts) != 5 or parts[0] != "PID":
        return None
    try:
        return int(parts[1]), int(parts[2]), int(parts[3]), int(parts[4])
    except ValueError:
        return None


def record_from_serial(port, baud, seconds, out_path):
    """Read the board for some seconds, save every line to a text file."""
    import serial

    with serial.Serial(port, baud, timeout=1) as ser, open(out_path, "w") as f:
        print(f"Recording {seconds} s... press RESET on the Nucleo now.")
        start = time.time()
        while time.time() - start < seconds:
            line = ser.readline().decode(errors="ignore").strip()
            if line:
                f.write(line + "\n")
    print(f"Saved raw log to {out_path}")


def load(path):
    """Read a log file, return lists: time [s], setpoint, measured, duty."""
    rows = []
    with open(path, encoding="utf-8", errors="ignore") as f:
        for line in f:
            r = parse_line(line)
            if r is not None:
                rows.append(r)
    if not rows:
        raise SystemExit(f"No 'PID,...' lines in {path}")

    t0 = rows[0][0]
    t = [(r[0] - t0) / 1000 for r in rows]  # ms -> s, starting from 0
    sp = [r[1] for r in rows]
    meas = [r[2] for r in rows]
    duty = [r[3] for r in rows]
    return t, sp, meas, duty


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--port", help="serial port, e.g. /dev/ttyACM0")
    ap.add_argument("--seconds", type=float, default=10, help="recording time with --port")
    ap.add_argument("--name", default="pid", help="log name with --port, e.g. kp2")
    ap.add_argument("--file", action="append", help="saved log (can be given many times)")
    ap.add_argument("--baud", type=int, default=115200)
    args = ap.parse_args()

    DOCS_DIR.mkdir(exist_ok=True)

    files = args.file or []
    if args.port:
        log_path = DOCS_DIR / f"{args.name}.txt"
        record_from_serial(args.port, args.baud, args.seconds, log_path)
        files.append(str(log_path))
    if not files:
        raise SystemExit("Give --port or at least one --file.")

    # two plots, one above the other, sharing the time axis
    fig, (ax_speed, ax_duty) = plt.subplots(2, 1, sharex=True, figsize=(9, 6))

    for path in files:
        t, sp, meas, duty = load(path)
        name = Path(path).stem  # 'docs/kp2.txt' -> 'kp2'
        ax_speed.plot(t, meas, label=name)
        ax_duty.plot(t, duty, label=name)

        # simple numbers: steady-state = average of the last 2 seconds
        last = [m for ti, m in zip(t, meas) if ti >= t[-1] - 2]
        steady = sum(last) / len(last)
        print(f"{name}: setpoint {sp[-1]} rpm, steady {steady:.1f} rpm, "
              f"error {sp[-1] - steady:.1f} rpm, max {max(meas)} rpm")

    ax_speed.plot(t, sp, "k--", label="setpoint")
    ax_speed.set_ylabel("wheel speed [rpm]")
    ax_speed.set_title("Speed step response (left wheel, wheels in the air)")
    ax_speed.grid(True, alpha=0.3)
    ax_speed.legend()

    ax_duty.set_xlabel("time [s]")
    ax_duty.set_ylabel("PWM duty [permille]")
    ax_duty.grid(True, alpha=0.3)

    fig.tight_layout()
    out = DOCS_DIR / "pid_step.png"
    fig.savefig(out, dpi=150)
    print(f"Saved {out}")


if __name__ == "__main__":
    main()
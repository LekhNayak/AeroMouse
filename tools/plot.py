"""Plot an aero_sim CSV trace.

    python tools/plot.py out/clutch_sweep.csv          # writes out/clutch_sweep.png
    python tools/plot.py out/clutch_sweep.csv --show   # also opens a window
"""
import argparse
import csv
import os
import sys

PADS = ["index", "index side (clutch)", "middle", "ring", "pinky"]


def load(path):
    with open(path, newline="") as f:
        rows = list(csv.DictReader(f))
    if not rows:
        sys.exit(f"{path}: no rows")
    cols = {k: [] for k in rows[0]}
    for r in rows:
        for k, v in r.items():
            cols[k].append(v)
    num = {}
    for k, v in cols.items():
        try:
            num[k] = [float(x) for x in v]
        except ValueError:
            num[k] = v  # text column (haptic)
    return num


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("csv")
    ap.add_argument("--show", action="store_true", help="open an interactive window")
    ap.add_argument("--png", help="output image (default: next to the CSV)")
    args = ap.parse_args()

    import matplotlib

    if not args.show:
        matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    d = load(args.csv)
    t = [x / 1000.0 for x in d["t_ms"]]
    has_batt = any(p >= 0 for p in d["battery_pct"])
    n = 4 if has_batt else 3
    fig, ax = plt.subplots(n, 1, sharex=True, figsize=(11, 2.6 * n), constrained_layout=True)
    fig.suptitle(os.path.basename(args.csv))

    # 1. Cursor position and wheel.
    ax[0].plot(t, d["cursor_x"], label="cursor x")
    ax[0].plot(t, d["cursor_y"], label="cursor y")
    wheel_total, pan_total, w, p = [], [], 0, 0
    for a, b in zip(d["wheel"], d["pan"]):
        w += a
        p += b
        wheel_total.append(w)
        pan_total.append(p)
    if any(wheel_total) or any(pan_total):
        ax2 = ax[0].twinx()
        ax2.step(t, wheel_total, where="post", color="tab:green", alpha=0.7, label="wheel (detents)")
        ax2.step(t, pan_total, where="post", color="tab:olive", alpha=0.7, label="pan (detents)")
        ax2.set_ylabel("detents")
        ax2.legend(loc="lower right", fontsize=8)
    ax[0].set_ylabel("counts")
    ax[0].legend(loc="upper left", fontsize=8)
    ax[0].grid(alpha=0.3)

    # 2. Hand rates: commanded vs estimated by the core.
    ax[1].plot(t, d["yaw_true_dps"], color="tab:blue", alpha=0.35, label="yaw (true)")
    ax[1].plot(t, d["yaw_est_dps"], color="tab:blue", label="yaw (core)")
    ax[1].plot(t, d["pitch_true_dps"], color="tab:orange", alpha=0.35, label="pitch (true)")
    ax[1].plot(t, d["pitch_est_dps"], color="tab:orange", label="pitch (core)")
    ax[1].set_ylabel("deg/s")
    ax[1].legend(loc="upper left", fontsize=8, ncol=4)
    ax[1].grid(alpha=0.3)

    # 3. Contacts, buttons, freeze and link.
    for i, name in enumerate(PADS):
        raw = [((int(v) >> i) & 1) * 0.8 + i for v in d["raw_contacts"]]
        act = [((int(v) >> i) & 1) * 0.8 + i for v in d["active_contacts"]]
        ax[2].step(t, raw, where="post", color="0.75", lw=1)
        ax[2].step(t, act, where="post", lw=1.5, label=name)
    base = len(PADS)
    ax[2].step(t, [base + (int(b) & 1) * 0.8 for b in d["buttons"]], where="post", color="k", label="left button")
    ax[2].step(t, [base + 1 + ((int(b) >> 1) & 1) * 0.8 for b in d["buttons"]], where="post", color="0.3", label="right button")
    ax[2].fill_between(t, -0.5, base + 2, where=[f > 0 for f in d["frozen"]], color="tab:red", alpha=0.12, step="post", label="click freeze")
    ax[2].fill_between(t, -0.5, base + 2, where=[c < 1 for c in d["connected"]], color="0.5", alpha=0.15, step="post", label="link down")
    for ti, h in zip(t, d["haptic"]):
        if h:
            ax[2].annotate(h, (ti, base + 1.9), fontsize=7, rotation=90, va="top", color="tab:purple")
    ax[2].set_yticks([i + 0.4 for i in range(base + 2)])
    ax[2].set_yticklabels(PADS + ["left", "right"], fontsize=8)
    ax[2].legend(loc="upper right", fontsize=7, ncol=3)

    # 4. Battery.
    if has_batt:
        ax[3].plot(t, d["battery_pct"], label="state of charge")
        rep_t = [ti for ti, r in zip(t, d["battery_report"]) if r >= 0]
        rep_v = [r for r in d["battery_report"] if r >= 0]
        ax[3].plot(rep_t, rep_v, "o", label="BLE Battery Level report")
        for y in (15, 5, 2):
            ax[3].axhline(y, color="tab:red", lw=0.8, ls="--")
        ax[3].set_ylabel("%")
        ax[3].legend(fontsize=8)
        ax[3].grid(alpha=0.3)

    ax[-1].set_xlabel("time (s)")
    png = args.png or os.path.splitext(args.csv)[0] + ".png"
    fig.savefig(png, dpi=110)
    print(f"wrote {png}")
    if args.show:
        plt.show()


if __name__ == "__main__":
    main()

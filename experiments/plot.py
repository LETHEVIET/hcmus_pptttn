# /// script
# requires-python = ">=3.10"
# dependencies = [
#   "matplotlib>=3.8",
#   "pandas>=2.0",
# ]
# ///
"""
Read CSVs produced by the C++ experiments and generate vector charts
used in the slide deck.

  results/benchmark.csv  →  ../slides/figures/benchmark.pdf
  results/newton.csv     →  ../slides/figures/newton_convergence.pdf

Run:
  uv run plot.py
"""

from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
import pandas as pd

HERE = Path(__file__).parent
RESULTS = HERE / "results"
FIGURES = HERE.parent / "slides" / "figures"
FIGURES.mkdir(parents=True, exist_ok=True)

# Slide uses serif Computer Modern; matplotlib default is fine visually.
plt.rcParams.update(
    {
        "font.size": 10,
        "axes.titlesize": 11,
        "axes.labelsize": 10,
        "legend.fontsize": 9,
        "figure.dpi": 120,
    }
)

MAIN_BLUE = "#185FA5"
ACCENT_GREEN = "#0F6E56"
ORANGE = "#E58A1C"


def plot_exp1() -> None:
    df = pd.read_csv(RESULTS / "exp1_error.csv")
    n = df["n"].values

    fig, ax = plt.subplots(figsize=(6.0, 3.8))
    ax.loglog(
        n, df["float_err"], "o-", color=ORANGE, label="float", linewidth=2, markersize=6
    )
    ax.loglog(
        n,
        df["double_err"],
        "s-",
        color=MAIN_BLUE,
        label="double",
        linewidth=2,
        markersize=6,
    )
    ax.loglog(
        n,
        df["mp50_err"],
        "^-",
        color=ACCENT_GREEN,
        label="mpfr_float_50",
        linewidth=2,
        markersize=6,
    )

    ax.set_xlabel("Số phép cộng $n$")
    ax.set_ylabel("Sai số tuyệt đối $|S_n - n/3|$")
    ax.set_title("Tích lũy sai số khi cộng $1/3$ liên tiếp")
    ax.grid(True, linestyle=":", alpha=0.5, which="both")
    ax.legend(frameon=False, loc="upper left")

    out = FIGURES / "error_accumulation.pdf"
    fig.tight_layout()
    fig.savefig(out)
    plt.close(fig)
    print(f"wrote {out.relative_to(HERE.parent)}")


def plot_benchmark() -> None:
    df = pd.read_csv(RESULTS / "benchmark.csv")
    bits = df["bits"].astype(str).tolist()
    x = np.arange(len(bits))
    w = 0.27

    fig, ax = plt.subplots(figsize=(6.0, 3.8))
    ax.bar(x - w, df["mpfr_raw_ms"], w, label="GNU MPFR", color=MAIN_BLUE)
    ax.bar(x, df["boost_mpfr_ms"], w, label="Boost + mpfr_float", color=ACCENT_GREEN)
    ax.bar(x + w, df["cpp_dec_ms"], w, label="Boost + cpp_dec_float", color=ORANGE)

    ax.set_xticks(x)
    ax.set_xticklabels(bits)
    ax.set_xlabel("Độ chính xác (bit)")
    ax.set_ylabel("Thời gian (ms)")
    ax.set_title(f"1 triệu phép sqrt — trung vị của {5} lần đo")
    ax.grid(True, axis="y", linestyle=":", alpha=0.5)
    ax.legend(frameon=False, loc="upper left")

    out = FIGURES / "benchmark.pdf"
    fig.tight_layout()
    fig.savefig(out)
    plt.close(fig)
    print(f"wrote {out.relative_to(HERE.parent)}")


def plot_newton() -> None:
    df = pd.read_csv(RESULTS / "newton.csv")
    floor = -220
    yd   = df["log10_err_double"].clip(lower=floor)
    y100 = df["log10_err_100dps"].clip(lower=floor)
    y200 = df["log10_err_200dps"].clip(lower=floor)
    k = df["iteration"]

    fig, ax = plt.subplots(figsize=(6.0, 3.8))
    # Three curves overlap for the first ~4 iterations (algorithmic
    # convergence dominates), then fan out at each precision's floor:
    # double saturates near 10^-16, mp100 near 10^-100, mp200 near 10^-200.
    ax.plot(k, yd,   "o-", color=ORANGE,       label="double",       linewidth=2, markersize=6)
    ax.plot(k, y100, "s-", color=MAIN_BLUE,    label="100 chữ số",   linewidth=2, markersize=6)
    ax.plot(k, y200, "^-", color=ACCENT_GREEN, label="200 chữ số",   linewidth=2, markersize=6)
    ax.set_xlabel("Bước lặp $k$")
    ax.set_ylabel(r"$\log_{10}\,|x_k - \sqrt{2}|$")
    ax.set_title("Hội tụ Newton–Raphson theo độ chính xác")
    ax.grid(True, linestyle=":", alpha=0.5)
    ax.legend(frameon=False, loc="upper right")
    ax.set_xticks(range(0, int(k.max()) + 1))

    out = FIGURES / "newton_convergence.pdf"
    fig.tight_layout()
    fig.savefig(out)
    plt.close(fig)
    print(f"wrote {out.relative_to(HERE.parent)}")


if __name__ == "__main__":
    plot_exp1()
    plot_benchmark()
    plot_newton()

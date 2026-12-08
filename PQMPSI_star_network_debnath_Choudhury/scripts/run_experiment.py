import argparse
import subprocess
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description="Run party-count and set-size sweeps.")
    parser.add_argument("--executable", required=True, help="Path to pqmpsi_benchmark")
    parser.add_argument("--parties", nargs="+", type=int, default=[3, 5, 10])
    parser.add_argument("--set-sizes", nargs="+", type=int, default=[1000, 10000])
    parser.add_argument("--intersection-size", type=int, default=100)
    parser.add_argument("--false-positive-rate", type=float, default=0.01)
    parser.add_argument("--runs", type=int, default=3)
    parser.add_argument("--output", default="results/raw/benchmark.csv")
    args = parser.parse_args()

    executable = str(Path(args.executable))
    for parties in args.parties:
        for set_size in args.set_sizes:
            if args.intersection_size > set_size:
                parser.error("intersection size cannot exceed any requested set size")
            subprocess.run(
                [
                    executable,
                    "--parties", str(parties),
                    "--set-size", str(set_size),
                    "--intersection-size", str(args.intersection_size),
                    "--false-positive-rate", str(args.false_positive_rate),
                    "--runs", str(args.runs),
                    "--output", args.output,
                ],
                check=True,
            )


if __name__ == "__main__":
    main()

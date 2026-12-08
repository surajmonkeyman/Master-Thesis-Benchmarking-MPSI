import argparse
import csv
import statistics
from collections import defaultdict
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description="Summarize simulator CSV results.")
    parser.add_argument("input", help="Input CSV written by pqmpsi_benchmark")
    parser.add_argument("--output", help="Optional output CSV for grouped averages")
    args = parser.parse_args()

    groups = defaultdict(list)
    with Path(args.input).open(newline="", encoding="utf-8") as source:
        for row in csv.DictReader(source):
            key = (int(row["parties"]), int(row["set_size"]))
            groups[key].append(row)
    if not groups:
        parser.error("input CSV contains no benchmark rows")

    summaries = []
    for (parties, set_size), rows in sorted(groups.items()):
        summaries.append({
            "parties": parties,
            "set_size": set_size,
            "runs": len(rows),
            "mean_result_size": statistics.mean(int(row["result_size"]) for row in rows),
            "mean_false_positive_candidates": statistics.mean(
                int(row["false_positive_candidates"]) for row in rows
            ),
            "mean_total_computation_us": statistics.mean(
                int(row["total_computation_us"]) for row in rows
            ),
            "mean_wall_us": statistics.mean(int(row["wall_us"]) for row in rows),
            "estimated_communication_bytes": int(rows[-1]["total_estimated_bytes"]),
        })

    if args.output:
        output_path = Path(args.output)
        if output_path.parent != Path("."):
            output_path.parent.mkdir(parents=True, exist_ok=True)
        with output_path.open("w", newline="", encoding="utf-8") as destination:
            writer = csv.DictWriter(destination, fieldnames=summaries[0].keys())
            writer.writeheader()
            writer.writerows(summaries)
    else:
        for summary in summaries:
            print(
                f"parties={summary['parties']}, set_size={summary['set_size']}, "
                f"runs={summary['runs']}, mean_result_size={summary['mean_result_size']:.2f}, "
                f"mean_compute_us={summary['mean_total_computation_us']:.2f}, "
                f"mean_wall_us={summary['mean_wall_us']:.2f}, "
                f"estimated_communication_bytes={summary['estimated_communication_bytes']}"
            )


if __name__ == "__main__":
    main()

#!/usr/bin/env python3

# Copyright (C) 2026 Ivan Pinezhaninov <ivan.pinezhaninov@gmail.com>
#
# This file is part of the Path-to-Regex which can be found at
# https://github.com/IvanPinezhaninov/path_to_regex/.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
# IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
# DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
# OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR
# THE USE OR OTHER DEALINGS IN THE SOFTWARE.

"""Compare two path_to_regex benchmark CSV files."""

import argparse
import csv
from pathlib import Path


def load(path: Path) -> dict[tuple[str, str, str], tuple[float, float]]:
    with path.open(newline="", encoding="utf-8") as source:
        rows = csv.DictReader(source)
        return {
            (row["kind"], row["routes"], row["position"]):
                (float(row["ns_per_operation"]), float(row["allocations_per_operation"]))
            for row in rows
        }


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("baseline", type=Path)
    parser.add_argument("current", type=Path)
    args = parser.parse_args()

    baseline = load(args.baseline)
    current = load(args.current)
    print("kind,routes,position,baseline_ns,current_ns,speedup,baseline_allocations,current_allocations")
    for key in sorted(baseline.keys() & current.keys()):
        baseline_ns, baseline_allocations = baseline[key]
        current_ns, current_allocations = current[key]
        speedup = baseline_ns / current_ns if current_ns else float("inf")
        print(",".join((*key, f"{baseline_ns:.2f}", f"{current_ns:.2f}", f"{speedup:.3f}",
                        f"{baseline_allocations:.2f}", f"{current_allocations:.2f}")))


if __name__ == "__main__":
    main()

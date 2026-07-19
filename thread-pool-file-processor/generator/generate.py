#!/usr/bin/env python3
"""
COMP 350 P3 - File Generator
Writes text files to /data/input and signals completion with done.sentinel.
Do not modify this file.

Environment variables:
  NUM_FILES  - number of files to generate (default: 5)
  FILE_DELAY - seconds to wait between files (default: 0.2)
"""
import os
import time

INPUT_DIR = "/data/input"
NUM_FILES = int(os.environ.get("NUM_FILES", "5"))
FILE_DELAY = float(os.environ.get("FILE_DELAY", "0.2"))

TEMPLATES = [
    "the quick brown fox jumps over the lazy dog",
    "concurrent programming requires careful synchronization",
    "threads share memory unlike separate processes",
    "a mutex protects shared state from data races",
    "condition variables allow threads to wait efficiently",
    "a thread pool maintains a fixed set of worker threads",
    "graceful shutdown drains the queue before stopping",
]


def main():
    os.makedirs(INPUT_DIR, exist_ok=True)

    for i in range(NUM_FILES):
        filename = f"file_{i:04d}.txt"
        filepath = os.path.join(INPUT_DIR, filename)
        content = TEMPLATES[i % len(TEMPLATES)]
        with open(filepath, "w") as f:
            f.write(content + "\n")
        print(f"[generator] wrote {filename}", flush=True)
        if FILE_DELAY > 0:
            time.sleep(FILE_DELAY)

    sentinel = os.path.join(INPUT_DIR, "done.sentinel")
    with open(sentinel, "w") as f:
        f.write("done\n")
    print("[generator] wrote done.sentinel", flush=True)


if __name__ == "__main__":
    main()
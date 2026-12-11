#!/usr/bin/env python3
"""Vérifie la première rafale audio de 80 mots de Warum dans une trace NEOST_DSP_HOST_TRACE."""
import argparse
from collections import deque


def check_trace(lines):
    # Signature de la première rafale de 16 bits, après les échanges de commande.
    prefix = (0x8080, 0x7779, 0x7573)
    recent = deque(maxlen=len(prefix))
    received = []
    written = []
    overruns = 0
    for line in lines:
        if not line.startswith("DSP-HOST "):
            continue
        _, tick, event, data, pc, _, txde, hrdf = line.split()
        sample = (int(tick), int(data, 16))
        if not written:
            if event == "TXH":
                recent.clear()
            elif event == "TXL":
                recent.append([sample, []])
                if tuple(word for (_, word), _ in recent) == prefix:
                    written = [item for item, _ in recent]
                    received = [item for _, reads in recent for item in reads]
            elif event == "HRX" and pc == "pc=25AA" and recent:
                recent[-1][1].append(sample)
            continue
        # TXH ouvre la commande 24 bits qui suit le bloc audio.
        if event == "TXH":
            break
        if event == "TXL":
            written.append(sample)
            overruns += txde == "TXDE=0" and hrdf == "HRDF=1"
        elif event == "HRX" and pc == "pc=25AA":
            received.append(sample)
    else:
        raise ValueError("incomplete trace: audio burst or following command missing")
    print(f"{len(written)} writes, {len(received)} reads, {overruns} TXL overruns after prefix")
    for index, ((tx, expected), (rx, actual)) in enumerate(zip(written, received), 1):
        if actual != expected:
            print(f"word {index}: TXL={expected:06X} at {tx}, HRX={actual:06X} at {rx}")
            return False
    return len(written) == len(received) == 80 and not overruns


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=argparse.FileType("r"))
    args = parser.parse_args()
    with args.log:
        raise SystemExit(0 if check_trace(args.log) else 1)

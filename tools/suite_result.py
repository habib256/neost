"""Compte rendu d'une sous-suite à run_all, indépendant des messages du journal."""
from __future__ import annotations

import json

PREFIX = "NEOST_RESULT "


def report_cases(executed: int, skipped: int) -> None:
    print(PREFIX + json.dumps({"executed": executed, "skipped": skipped}))


def parse_counts(line: str) -> tuple[int, int]:
    data = json.loads(line[len(PREFIX):])
    if not isinstance(data, dict) or any(
        type(data.get(key)) is not int or data[key] < 0 for key in ("executed", "skipped")
    ):
        raise ValueError("expected non-negative integer counts")
    return data["executed"], data["skipped"]

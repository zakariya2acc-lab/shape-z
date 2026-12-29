#!/usr/bin/env python3
"""Validate Hub recipes and campaign progression before building the ROM."""

from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
HUB_SOURCE = ROOT / "source" / "hub.c"
GAME_SOURCE = ROOT / "source" / "game.c"

SHAPE_CODES = set("CRWS")
COLOR_CODES = set("rgby pcwu".replace(" ", ""))


def validate_shape_code(code: str, name: str) -> int:
    layers = code.split(":")
    if not 1 <= len(layers) <= 4:
        raise ValueError(f"{name}: expected 1-4 layers, got {len(layers)}")

    active_parts = 0
    for layer_number, layer in enumerate(layers, start=1):
        if len(layer) != 8:
            raise ValueError(
                f"{name}: layer {layer_number} must contain four shape/color pairs"
            )

        for offset in range(0, 8, 2):
            shape, color = layer[offset], layer[offset + 1]
            if shape == "-" and color == "-":
                continue
            if shape not in SHAPE_CODES:
                raise ValueError(f"{name}: invalid shape code {shape!r}")
            if color not in COLOR_CODES:
                raise ValueError(f"{name}: invalid color code {color!r}")
            active_parts += 1

    if active_parts == 0:
        raise ValueError(f"{name}: recipe cannot be empty")
    return len(layers)


def main() -> int:
    source = HUB_SOURCE.read_text(encoding="utf-8")
    pattern = re.compile(
        r'\{\s*"([^"]+)"\s*,\s*"([^"]+)"\s*,\s*(\d+)\s*\}'
    )
    records = [
        (code, name, int(goal))
        for code, name, goal in pattern.findall(source)
    ]

    campaign = [row for row in records if row[2] > 0]
    freeplay = [row for row in records if row[2] == 0]

    if len(campaign) != 12:
        raise ValueError(f"Expected 12 campaign orders, found {len(campaign)}")
    if len(freeplay) != 4:
        raise ValueError(f"Expected 4 freeplay recipes, found {len(freeplay)}")

    goals = [goal for _, _, goal in campaign]
    if goals != sorted(goals) or len(set(goals)) != len(goals):
        raise ValueError("Campaign delivery goals must be strictly increasing")
    if goals[0] != 10 or goals[-1] != 405:
        raise ValueError("Campaign must begin at 10 deliveries and finish at 405")

    for code, name, _ in campaign + freeplay:
        validate_shape_code(code, name)

    # Unlocks must be available by the first Hub order that requires each machine.
    game_source = GAME_SOURCE.read_text(encoding="utf-8")
    unlock_checks = {
        "BUILDING_CUTTER": 25,
        "BUILDING_ROTATER": 45,
        "BUILDING_PAINTER": 90,
        "BUILDING_MIXER": 155,
        "BUILDING_STACKER": 240,
    }
    for machine, first_needed in unlock_checks.items():
        match = re.search(
            rf"case {machine}:\\s*(?:case [A-Z_]+:\\s*)*"
            rf"return delivered >= (\\d+)",
            game_source,
        )
        if match is None:
            raise ValueError(f"Missing unlock rule for {machine}")
        unlock_at = int(match.group(1))
        if unlock_at > first_needed:
            raise ValueError(
                f"{machine} unlocks at {unlock_at}, after its first "
                f"campaign use at {first_needed}"
            )

    if any(len(code.split(":")) != 4 for code, _, _ in freeplay):
        raise ValueError("Every freeplay recipe must use four shape layers")

    print(
        f"Validated {len(campaign)} campaign orders and "
        f"{len(freeplay)} four-layer freeplay recipes."
    )
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError) as exc:
        print(f"Content validation failed: {exc}", file=sys.stderr)
        raise SystemExit(1)

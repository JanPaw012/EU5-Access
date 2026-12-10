"""Join metadata-only frontend surveys with the local GUI catalog."""

import argparse
import json
from collections import defaultdict
from pathlib import Path


def load_json(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def name_id(name):
    value = 14695981039346656037
    for byte in name.encode("utf-8"):
        value = ((value ^ byte) * 1099511628211) & ((1 << 64) - 1)
    return f"{value:016x}"


def index_catalog(catalog):
    names = defaultdict(set)
    menu_candidates = set()
    menu_declarations = 0
    for row in catalog["rows"]:
        # A declaration can be instantiated in a different phase. Keep that
        # provenance, including duplicates, when correlating an observed name.
        candidate = row["phase"] == "main_menu" and row["group"] == "window_candidate"
        if candidate:
            menu_declarations += 1
        name = row.get("name") or row.get("declared_name")
        # A top-level instance can have a named template and no explicit name.
        # Correlate that template only as a candidate, never as instance proof.
        if not name and row["group"] == "window_candidate" and row["declared_type"].endswith(("_window", "_dialog")):
            name = row["declared_type"]
        if not name:
            continue
        names[name_id(name)].add((name, row["source"]))
        if candidate:
            menu_candidates.add(name)
    return names, menu_candidates, menu_declarations


def read_survey(path, exe):
    receipt = load_json(path)
    value = receipt["Result"]
    if (receipt.get("ExpectedExe", "").casefold() != exe.casefold()
            or receipt.get("BuildWerror") is not True
            or value.get("kind") != "EU55D52FrontendSurfaceSurvey"
            or value.get("identity") is not True
            or value.get("text_logged") is not False
            or value.get("action_ready") is not False
            or value.get("private_payload_reads") != 0
            or value.get("game_calls") != 0):
        raise ValueError(f"Niepotwierdzona próbka metadanych: {path.name}")
    return value


def describe_window(row, catalog_names):
    declarations = sorted(catalog_names.get(row["name_id"], ()))
    names = {name for name, _ in declarations}
    return {
        "window": next(iter(names)) if len(names) == 1 else None,
        "declared_in": [source for _, source in declarations] if len(names) == 1 else [],
        "slot": row["slot"],
        "layer": row["layer"],
        "ordinal": row["ordinal"],
        "state": row["state"],
        "priority_member": row["priority_member"],
        "single_priority_candidate": row.get("single_priority_candidate"),
        "positive_bounds": row.get("positive_bounds"),
        "structural_buttons": row["button_count"] if row["buttons_collected"] else None,
        "composite_buttons": row.get("composite_button_count"),
    }


def observation_key(row):
    return row["object_id"], row["name_id"], row["vtable_rva"]


def compare(catalog, receipts, independent):
    names, menu_candidates, menu_declarations = index_catalog(catalog)
    samples = [read_survey(path, catalog["exe_sha256"]) for path in receipts]
    first = samples[0]
    if not independent and any((sample["pid"], sample["creation"]) != (first["pid"], first["creation"]) for sample in samples):
        raise ValueError("Próbki do porównania muszą pochodzić z tej samej sesji EU5.")
    observed_windows = set()
    reports = []
    previous = {}
    for path, sample in zip(receipts, samples):
        current = {observation_key(row): row for row in sample["surfaces"]}
        if len(current) != len(sample["surfaces"]):
            raise ValueError(f"Powtórzony obiekt w próbce: {path.name}")
        windows = [describe_window(row, names) for row in sample["surfaces"]]
        observed_windows.update(window["window"] for window in windows)
        changes = []
        if reports and not independent:
            for key, row in current.items():
                before = previous.get(key)
                placement = "slot", "layer", "ordinal", "state", "priority_member"
                if before is None or any(before[field] != row[field] for field in placement):
                    changes.append({**describe_window(row, names), "previous_state": before["state"] if before else "absent"})
            for key, row in previous.items():
                if key not in current:
                    changes.append({**describe_window(row, names), "state": "absent", "previous_state": row["state"]})
        reports.append({
            "receipt": path.name,
            "attached_rows": len(current),
            "priority_covered": sample["priority_covered"],
            "competing_input": sample.get("competing_input"),
            "candidates": [window for window in windows if window["state"] == "candidate"],
            "changes": changes,
        })
        previous = current
    return {
        "exe": catalog["exe_sha256"],
        "menu_catalog_declarations": menu_declarations,
        "menu_catalog_candidate_names": len(menu_candidates),
        "menu_candidates_attached_in_samples": sorted(observed_windows & menu_candidates),
        "menu_candidates_without_attachment_evidence": sorted(menu_candidates - observed_windows),
        "samples": reports,
        "confirms_active_window": False,
        "admits_actions": False,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--catalog", type=Path, required=True)
    parser.add_argument("--independent", action="store_true", help="Summarize separate sessions without inferring transitions.")
    parser.add_argument("receipts", type=Path, nargs="+")
    args = parser.parse_args()
    try:
        report = compare(load_json(args.catalog), args.receipts, args.independent)
    except (OSError, KeyError, ValueError) as error:
        parser.exit(2, f"{error}\n")
    print(json.dumps(report, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()

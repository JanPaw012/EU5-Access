"""Compare saved EU5 GUI declarations and rederived PE/RTTI candidates."""
from __future__ import annotations

from collections import Counter, defaultdict

from eu5_gui_catalog import HASH, SCHEMA
from eu5_gui_contracts import Refusal


def catalog_index(catalog):
    if (catalog.get("kind") != "EU5GuiCatalog" or catalog.get("schema") != SCHEMA
            or not HASH.fullmatch(catalog.get("exe_sha256", ""))):
        raise Refusal("invalid_reference_catalog")
    files = catalog["files"]
    grouped = defaultdict(list)
    ids = set()
    for row in catalog["rows"]:
        if (row["id"] in ids or row["source"] not in files
                or files[row["source"]]["status"] != "parsed"
                or not HASH.fullmatch(row["declaration_sha256"]) or not HASH.fullmatch(row["dependencies_sha256"])):
            raise Refusal("invalid_reference_catalog_row")
        ids.add(row["id"])
        grouped[row["identity"]].append(row)
    return grouped


def compare_gui(before, after):
    old, new = catalog_index(before), catalog_index(after)
    previous_files, current_files = before["files"], after["files"]
    refused = {
        "reference": sorted(path for path, entry in previous_files.items() if entry["status"] != "parsed"),
        "current": sorted(path for path, entry in current_files.items() if entry["status"] != "parsed"),
    }
    files = defaultdict(list)
    for path in sorted(previous_files.keys() | current_files.keys()):
        previous, current = previous_files.get(path), current_files.get(path)
        if path in refused["reference"] or path in refused["current"]:
            state = "unobservable"
        elif previous is None:
            state = "added"
        elif current is None:
            state = "removed"
        elif previous["sha256"] != current["sha256"]:
            state = "changed"
        else:
            continue
        files[state].append(path)
    changes, unchanged = [], 0
    for identity in sorted(old.keys() | new.keys()):
        previous, current = old.get(identity, []), new.get(identity, [])
        row = (current or previous)[0]
        source = row["source"]
        if len(previous) > 1 or len(current) > 1:
            status, details = "ambiguous", ["repeated_identity"]
        elif source in refused["reference"] or source in refused["current"]:
            status, details = "unobservable", ["parse_refusal"]
        elif not previous:
            status, details = "added", []
        elif not current:
            status, details = "removed", []
        else:
            old_row = previous[0]
            details = []
            if old_row["declaration_sha256"] != row["declaration_sha256"]:
                details.append("declaration_changed")
            if old_row["dependencies_sha256"] != row["dependencies_sha256"]:
                details.append("type_or_template_dependency_changed")
            if old_row["group"] != row["group"]:
                details.append("classification_changed")
            if not details:
                unchanged += 1
                continue
            status = "changed"
        changes.append({"identity": identity, "source": source, "phase": row["phase"],
                        "group": row["group"], "status": status, "details": details})
    return {"status": "partial" if any(refused.values()) else "compared",
            "reference_exe_sha256": before["exe_sha256"], "current_exe_sha256": after["exe_sha256"],
            "unchanged_rows": unchanged, "counts": dict(sorted(Counter(row["status"] for row in changes).items())),
            "files": dict(files), "parse_refusals": refused, "changes": changes}


def role_index(report):
    if (report.get("kind") != "EU5GuiTypeCandidates" or report.get("schema") != 1
            or report.get("status") != "candidate_only" or not report.get("snapshot_stable")
            or not HASH.fullmatch(report.get("sha256_before") or "")
            or report["sha256_before"].lower() != (report.get("sha256_after") or "").lower()):
        raise Refusal("invalid_reference_rtti")
    types = {row["role"]: row for row in report["types"]}
    if not types or len(types) != report["required_role_count"] or len(types) != len(report["types"]):
        raise Refusal("invalid_reference_rtti_roles")
    return types


def compare_rtti(reference, current):
    old = role_index(reference) if reference else {}
    if current["status"] != "candidate_only":
        return {"status": "refused", "reference_exe_sha256": reference["sha256_before"] if reference else None,
                "changes": [], "refusals": current["refusals"]}
    new = role_index(current)
    changes = []
    for role in sorted(old.keys() | new.keys()):
        before, after = old.get(role), new.get(role)
        if before is None:
            state = "candidate_without_reference"
        elif after is None:
            state = "role_no_longer_in_profile"
        elif (before["exact_type_name"], before["base_names"]) != (after["exact_type_name"], after["base_names"]):
            state = "type_or_hierarchy_changed"
        elif before["primary_vtable_rva"] != after["primary_vtable_rva"]:
            state = "primary_vtable_moved"
        else:
            state = "same_static_type_and_vtable_rva"
        changes.append({"role": role, "status": state,
                        "previous_primary_vtable_rva": before["primary_vtable_rva"] if before else None,
                        "current_primary_vtable_rva": after["primary_vtable_rva"] if after else None})
    return {"status": "compared" if reference else "no_reference",
            "reference_exe_sha256": reference["sha256_before"] if reference else None,
            "counts": dict(sorted(Counter(row["status"] for row in changes).items())), "changes": changes}


def recheck_queue(catalog, gui, rtti, reference=None):
    changed = {row["identity"]: row for row in gui.get("changes", [])}
    old_covered = {row["coverage"]["id"]: row for row in reference["rows"]
                   if "id" in row["coverage"]} if reference else {}
    native_review = rtti["status"] == "refused" or any(
        row["status"] in {"type_or_hierarchy_changed", "role_no_longer_in_profile"}
        for row in rtti.get("changes", [])
    )
    queue = []
    for row in catalog["rows"]:
        coverage = row["coverage"]
        if "id" not in coverage:
            continue
        reasons = []
        old = old_covered.get(coverage["id"])
        if row["identity"] in changed or (old and old["identity"] != row["identity"]):
            reasons.append("declaration_or_dependencies_need_review")
        if row["dependency_gaps"]:
            reasons.append("type_or_template_resolution_incomplete")
        if (coverage["status"] == "requires_recheck" or
                (reference and reference["exe_sha256"].lower() != catalog["exe_sha256"].lower())):
            reasons.append("runtime_contract_needs_recheck")
        if native_review:
            reasons.append("rtti_profile_needs_review")
        if reasons:
            queue.append({"id": coverage["id"], "title": coverage["title"], "source": row["source"], "reasons": reasons})
    for item in catalog["unlinked_evidence"]:
        queue.append({"id": item["id"], "title": item["title"], "source": None,
                      "reasons": ["runtime_contract_needs_recheck", item["reason"]]})
    return queue

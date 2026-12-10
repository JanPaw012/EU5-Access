"""Build a versioned GUI catalog directly from the installed game files."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import re
import sys

from derive_eu5_gui_types import derive
from eu5_gui_catalog import HASH, catalog, markdown
from eu5_gui_contracts import ROOT, Refusal, sha
from eu5_gui_update import compare_gui, compare_rtti, recheck_queue


def manifest_path(root):
    manifest = root.parent.parent / "appmanifest_3450310.acf"
    return manifest if root.parent.name.lower() == "common" and manifest.is_file() else None


def steam_build(root, manifest):
    if manifest is None:
        return None
    content = manifest.read_text(encoding="utf-8-sig")
    name = re.findall(r'"installdir"\s+"([^"]+)"', content)
    build = re.findall(r'"buildid"\s+"(\d+)"', content)
    return build[0] if name == [root.name] and len(build) == 1 else None


def access_profile(path, exe_sha):
    if path is None:
        return None
    data = json.loads(path.read_text(encoding="utf-8-sig"))
    expected, core = data["ExeHash"], data["Files"]["Core"]
    if not HASH.fullmatch(expected) or not HASH.fullmatch(core):
        raise Refusal("invalid_access_manifest_hash")
    return {"core_sha256": core, "expected_exe_sha256": expected,
            "matches_exe": exe_sha.lower() == expected.lower(), "basis": "access_install_manifest"}


def current_catalog(root, coverage, access):
    exe = (root / "binaries/eu5.exe").resolve(strict=True)
    if not exe.is_relative_to(root):
        raise Refusal("exe_path_outside_installation")
    manifest = manifest_path(root)
    guard = {path: sha(path) for path in (exe, manifest, access) if path is not None}
    exe_sha = guard[exe]
    profile = access_profile(access, exe_sha)
    result = catalog(root, exe_sha, steam_build(root, manifest), coverage, profile)
    if manifest_path(root) != manifest or any(sha(path) != digest for path, digest in guard.items()):
        raise Refusal("installation_changed_during_scan")
    return result


def write_new(path, content):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("x", encoding="utf-8", newline="\n") as stream:
        stream.write(content)


def check_outputs(root, *paths):
    actual = [path.resolve() for path in paths if path is not None]
    if len(actual) != len(set(actual)):
        raise Refusal("duplicate_output_path")
    for path in actual:
        if path.is_relative_to(root) or path.exists():
            raise Refusal("output_must_be_new_and_outside_installation")


def read_reference(path):
    if path is None:
        return None, None
    raw = path.read_bytes()
    return json.loads(raw.decode("utf-8-sig")), hashlib.sha256(raw).hexdigest()


def update_report(root, current, baseline_path, rtti_path):
    baseline, baseline_hash = read_reference(baseline_path)
    previous_rtti, rtti_hash = read_reference(rtti_path)
    if previous_rtti and previous_rtti.get("kind") == "EU5GuiUpdateReview":
        previous_rtti = previous_rtti["current_rtti"]
    exe = (root / "binaries/eu5.exe").resolve(strict=True)
    if not exe.is_relative_to(root):
        raise Refusal("exe_path_outside_installation")
    current_rtti = derive(exe)
    expected = current["exe_sha256"].lower()
    observed = [value.lower() for value in (current_rtti["sha256_before"], current_rtti["sha256_after"]) if value]
    if any(value != expected for value in observed) or sha(exe).lower() != expected:
        raise Refusal("exe_changed_between_catalog_and_rtti")
    if (baseline_path and sha(baseline_path) != baseline_hash) or (rtti_path and sha(rtti_path) != rtti_hash):
        raise Refusal("reference_changed_during_review")
    gui = compare_gui(baseline, current) if baseline is not None else {"status": "no_reference"}
    rtti = compare_rtti(previous_rtti, current_rtti)
    return {
        "kind": "EU5GuiUpdateReview", "schema": 1, "current_exe_sha256": expected,
        "current_steam_build": current["steam_build"], "access_profile": current["access_profile"],
        "reference_catalog_sha256": baseline_hash, "reference_rtti_report_sha256": rtti_hash,
        "gui_comparison": gui, "rtti_comparison": rtti, "current_rtti": current_rtti,
        "recheck_queue": recheck_queue(current, gui, rtti, baseline),
        "field_offsets": "unresolved", "native_abi": "unresolved",
        "runtime_compatibility": "not_measured", "dll_admission": False,
    }


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game-root", type=Path, required=True)
    parser.add_argument("--coverage", type=Path, default=ROOT / "docs/gui-coverage.json")
    parser.add_argument("--access-manifest", type=Path)
    parser.add_argument("--report", type=Path, required=True)
    parser.add_argument("--markdown", type=Path)
    parser.add_argument("--update-report", type=Path, help="Also rederive RTTI and report what to recheck")
    parser.add_argument("--reference-catalog", type=Path, help="Previous catalog JSON")
    parser.add_argument("--reference-rtti", type=Path, help="Previous RTTI candidates or update report")
    args = parser.parse_args(argv)
    if (args.reference_catalog or args.reference_rtti) and not args.update_report:
        parser.error("comparison references require --update-report")
    root = args.game_root.resolve()
    update = None
    try:
        check_outputs(root, args.report, args.markdown, args.update_report)
        report = current_catalog(root, args.coverage, args.access_manifest)
        if args.update_report:
            update = update_report(root, report, args.reference_catalog, args.reference_rtti)
        write_new(args.report, json.dumps(report, ensure_ascii=False, indent=2) + "\n")
        if args.markdown:
            write_new(args.markdown, markdown(report))
        if update:
            write_new(args.update_report, json.dumps(update, ensure_ascii=False, indent=2) + "\n")
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(f"Catalog refused: {error}", file=sys.stderr)
        return 2
    print(json.dumps(report["summary"], ensure_ascii=False))
    if update:
        print(json.dumps({"gui_comparison": update["gui_comparison"]["status"],
                          "rtti_comparison": update["rtti_comparison"]["status"],
                          "rtti_counts": update["rtti_comparison"].get("counts", {}),
                          "recheck_queue": len(update["recheck_queue"])}, ensure_ascii=False))
    return 2 if update and update["rtti_comparison"]["status"] == "refused" else 0


if __name__ == "__main__":
    sys.exit(main())

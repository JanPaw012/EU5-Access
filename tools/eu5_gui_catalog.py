"""Static EU5 window inventory. Only identifiers, fingerprints and evidence are exported.

Uses the reviewed CK3 Access parser through eu5_gui_contracts (aradix85, MIT).
The inventory and conservative dependency analysis are EU5 Access code.
"""
from __future__ import annotations

from collections import Counter, defaultdict
from dataclasses import dataclass
import hashlib
import json
from pathlib import Path
import re

from eu5_gui_contracts import COMMIT, Refusal, checked_parse, direct, reference_functions, sha


SCHEMA = 1
IDENTIFIER = re.compile(r"[A-Za-z0-9_][A-Za-z0-9_.:+-]{0,119}\Z")
DEFINITIONS = {"type", "local_type", "template", "local_template"}
WINDOW_TYPES = {
    "window", "lateralview", "lateralview_full", "select_menu_left", "select_menu_right",
    "basic_dialog", "basic_priority_dialog", "situation_panel", "disaster_panel",
    "organization_panel", "society_view", "save_menu",
}
HELPER_TYPES = {
    "alert_action", "alert_banner", "alert_tooltip_container", "button", "construction_marker",
    "icon", "mapobject_item", "OutlinerEntryBase", "textformatting", "texticon",
    "TooltipWidgetType", "toolbox_checkbutton",
}
GROUPS = ("window_candidate", "embedded_panel", "root_to_review", "auxiliary")
OPERATIONS = ("open", "read", "navigate", "actions", "return")
LEVELS = {"confirmed", "implemented", "partial", "missing", "unknown", "not_applicable"}
HASH = re.compile(r"[0-9a-f]{64}\Z", re.I)


def identifier(value):
    return value if isinstance(value, str) and IDENTIFIER.fullmatch(value) else None


def fingerprint(value):
    encoded = json.dumps(value, ensure_ascii=False, separators=(",", ":"), sort_keys=True)
    return hashlib.sha256(encoded.encode("utf-8")).hexdigest()


def phase(source):
    parts = Path(source).parts
    for name in ("main_menu", "in_game", "loading_screen"):
        if name in parts[:-1]:
            return name
    return "other"


def gui_sources(root):
    files = {}
    for prefix in ("game", "jomini", "clausewitz"):
        directory = root / prefix
        if not directory.is_dir():
            raise Refusal("missing_installation_directory:" + prefix)
        for path in directory.rglob("*.gui"):
            source = path.relative_to(root).as_posix()
            if not path.resolve().is_relative_to(root):
                raise Refusal("gui_path_outside_installation:" + source)
            files[source] = path
    if not files:
        raise Refusal("no_gui_sources")
    return dict(sorted(files.items()))


@dataclass(frozen=True)
class Definition:
    source: str
    name: str
    entry: dict
    digest: str


class Declarations:
    def __init__(self, parsed, walk):
        self.walk = walk
        self.local = defaultdict(list)
        self.shared = defaultdict(list)
        for source, entries in parsed.items():
            for entry in walk(entries):
                key, name = entry["key"], identifier(entry["arg"])
                if key not in DEFINITIONS or name is None:
                    continue
                definition = Definition(source, name, entry, fingerprint(entry))
                if key.startswith("local_"):
                    self.local[source, name].append(definition)
                else:
                    self.shared[name].append(definition)

    def lookup(self, source, name):
        # A local declaration is file-scoped. Global candidates are retained
        # across engine/game/DLC and phases. Load precedence is not inferred.
        return self.local.get((source, name)) or self.shared.get(name, ())

    def lineage(self, source, entry):
        names = []
        key = entry["key"]
        name = identifier(direct(entry, "name"))
        while key and key not in names and len(names) < 64:
            names.append(key)
            choices = self.lookup(source, key)
            if len(choices) != 1 or choices[0].entry["key"] not in {"type", "local_type"}:
                break
            definition = choices[0]
            source, key = definition.source, definition.entry["value"]
            name = name or identifier(direct(definition.entry, "name"))
        return names, name

    def dependencies(self, source, entry):
        """Track all plausible declarations and their transitive references.

        Include an entire declaration, including using/block overrides. This is
        a change detector, not a reconstruction of the effective engine layout.
        """
        definitions, gaps = {}, set()
        pending = [(source, entry)]
        while pending:
            origin, block = pending.pop()
            for node in self.walk([block]):
                key = node["key"]
                required = key == "using"
                if required or key in DEFINITIONS:
                    name = identifier(node["value"])
                elif node["body"] is not None:
                    name = identifier(key)
                else:
                    continue
                choices = self.lookup(origin, name)
                if required and not choices:
                    gaps.add(("unresolved_using" if name else "non_literal_using", name or "", origin))
                if len(choices) > 1:
                    gaps.add(("ambiguous_definition", name, origin))
                for definition in choices:
                    identity = (definition.source, definition.name, definition.digest)
                    if identity not in definitions:
                        definitions[identity] = identity
                        pending.append((definition.source, definition.entry))
        return sorted(definitions), sorted(gaps)


def category(source, names, name, nested):
    path = Path(source)
    contextual = set(part.lower() for part in path.parts[:-1])
    folded = (name or "").lower()
    helpers = contextual & {"debug", "editor", "gui_editor", "map_editor", "node_editor", "tools"}
    helper_file = path.stem in {"debug_menus", "ui_library"} or path.stem.startswith("editor_")
    if helpers or helper_file or phase(source) == "loading_screen" or folded.endswith(("_tooltip", "_cooltip")):
        return "auxiliary" if not nested else None
    if set(names) & WINDOW_TYPES:
        return "embedded_panel" if nested else "window_candidate"
    if nested:
        return None
    if (set(names) & HELPER_TYPES or "tooltip" in path.stem.lower()
            or "tooltips" in contextual or folded.endswith("_marker")):
        return "auxiliary"
    # A root widget or custom declaration may be an independent surface. Keep
    # it for triage instead of silently treating it as a window or a helper.
    return "root_to_review"


def surfaces(source, parsed, declarations):
    rows = []

    def visit(entries, parents=(), helper_root=False):
        for entry in entries:
            key = identifier(entry["key"])
            if entry["body"] is None or not key or key in DEFINITIONS or key == "types":
                continue
            names, name = declarations.lineage(source, entry)
            group = category(source, names, name, bool(parents))
            own_name = identifier(direct(entry, "name"))
            # Nested unnamed layout windows are common. Keep named nested
            # panels, and let a curated exact anchor nominate a nested widget.
            if parents and (not name or helper_root):
                group = None
            if group:
                rows.append((entry, parents, key, name, own_name, group))
            if not parents or not helper_root:
                visit(entry["body"], parents + (own_name or key,), helper_root or group == "auxiliary")

    visit(parsed)
    return rows


def load_evidence(path):
    evidence = json.loads(path.read_text(encoding="utf-8-sig"))
    if evidence.get("schema") != 1 or not isinstance(evidence.get("surfaces"), list):
        raise Refusal("invalid_coverage_manifest")
    ids = set()
    for item in evidence["surfaces"]:
        identity = item["id"]
        if identity in ids or not identifier(identity) or not item.get("evidence"):
            raise Refusal("invalid_or_duplicate_coverage_identity")
        ids.add(identity)
        for record in item["evidence"]:
            operations = record["operations"]
            if (not HASH.fullmatch(record["exe_sha256"]) or not record.get("report")
                or ("core_sha256" in record and not HASH.fullmatch(record["core_sha256"]))
                or set(operations) != set(OPERATIONS) or set(operations.values()) - LEVELS):
                raise Refusal("invalid_coverage_record:" + identity)
    return evidence["surfaces"]


def evidence_state(records, exe_sha, core_sha):
    current = [record for record in records if record["exe_sha256"].lower() == exe_sha.lower()
               and core_sha and record.get("core_sha256", "").lower() == core_sha.lower()]
    if len(current) > 1:
        raise Refusal("duplicate_coverage_for_exe")
    if not current:
        return "requires_recheck", dict.fromkeys(OPERATIONS, "unknown")
    operations = current[0]["operations"]
    levels = set(operations.values()) - {"not_applicable"}
    if levels == {"confirmed"}:
        state = "confirmed"
    elif levels and levels <= {"missing"}:
        state = "missing"
    elif levels & {"confirmed", "partial", "implemented"}:
        state = "partial" if levels & {"partial", "missing"} else "requires_recheck"
    else:
        state = "requires_recheck"
    return state, operations


def apply_evidence(rows, evidence, exe_sha, core_sha):
    linked, unlinked, matches_by_item = {}, [], {}
    for item in evidence:
        anchor = item.get("anchor")
        matches_by_item[item["id"]] = [row for row in rows
                                      if anchor and all(row.get(key) == value for key, value in anchor.items())]
    unique_claims = Counter(matches[0]["id"] for matches in matches_by_item.values() if len(matches) == 1)
    for item in evidence:
        anchor, matches = item.get("anchor"), matches_by_item[item["id"]]
        state, operations = evidence_state(item["evidence"], exe_sha, core_sha)
        data = {"id": item["id"], "title": item["title"], "routes": item.get("routes", []),
                "status": state, "operations": operations, "evidence": item["evidence"]}
        if len(matches) == 1 and unique_claims[matches[0]["id"]] == 1:
            linked[matches[0]["id"]] = data
            if matches[0]["group"] == "root_to_review":
                matches[0].update(group="window_candidate", classification="documented_surface_anchor")
        else:
            if anchor is None:
                reason = "runtime_only"
            elif not matches:
                reason = "anchor_missing"
            elif len(matches) > 1:
                reason = "anchor_ambiguous"
            else:
                reason = "conflicting_evidence_anchor"
            unlinked.append({**data, "anchor": anchor, "reason": reason, "matches": len(matches)})
    for row in rows:
        match = linked.get(row["id"])
        row["coverage"] = match or {"status": "undocumented", "operations": dict.fromkeys(OPERATIONS, "unknown")}
    return unlinked


def catalog(root, exe_sha, steam_build, evidence_file, access_profile=None):
    ck = reference_functions()
    sources = gui_sources(root)
    parsed, files = {}, {}
    for source, path in sources.items():
        raw = path.read_bytes()
        files[source] = {"sha256": hashlib.sha256(raw).hexdigest(), "phase": phase(source), "status": "parsed"}
        try:
            parsed[source] = checked_parse(ck, raw.decode("utf-8-sig"))
        except (Refusal, UnicodeError, RecursionError) as error:
            reason = str(error) if isinstance(error, Refusal) else type(error).__name__
            files[source].update(status="refused", reason=reason)
    declarations = Declarations(parsed, ck["walk"])
    rows = []
    for source, entries in parsed.items():
        occurrences = Counter()
        for entry, parents, key, name, own_name, group in surfaces(source, entries, declarations):
            anchor = "/".join((*parents, f"{key}:{name or '-'}"))
            identity = f"{source}::{anchor}"
            occurrences[identity] += 1
            dependencies, gaps = declarations.dependencies(source, entry)
            shortcuts = {identifier(node["value"]) for node in ck["walk"]([entry])
                         if node["key"] in {"shortcut", "keyboard_shortcut", "hotkey"}}
            rows.append({
                "id": f"{identity}#{occurrences[identity]}", "identity": identity,
                "source": source, "phase": phase(source), "group": group, "classification": "declaration",
                "name": name, "declared_name": own_name, "declared_type": key, "parents": parents,
                "declaration_sha256": fingerprint(entry), "dependencies_sha256": fingerprint((dependencies, gaps)),
                "dependency_files": sorted({source, *(item[0] for item in dependencies)}),
                "dependency_gaps": [{"code": code, "name": target, "source": origin} for code, target, origin in gaps],
                "declared_shortcuts_inside": sorted(shortcuts - {None}),
            })
    # Repeat identical identities visibly. Patch comparison never assigns them
    # by occurrence order. Coverage anchors must resolve to one row as well.
    multiplicities = Counter(row["identity"] for row in rows)
    for row in rows:
        row["ambiguous_identity"] = multiplicities[row["identity"]] > 1
    evidence_digest = sha(evidence_file)
    core_sha = access_profile["core_sha256"] if access_profile and access_profile["matches_exe"] else None
    unlinked = apply_evidence(rows, load_evidence(evidence_file), exe_sha, core_sha)
    if evidence_digest != sha(evidence_file):
        raise Refusal("coverage_manifest_changed_during_scan")
    if sources != gui_sources(root) or any(sha(path) != files[source]["sha256"] for source, path in sources.items()):
        raise Refusal("gui_sources_changed_during_scan")
    groups = {group: sum(row["group"] == group for row in rows) for group in GROUPS}
    candidates = [row for row in rows if row["group"] == "window_candidate"]
    coverage = Counter(row["coverage"]["status"] for row in candidates)
    return {
        "kind": "EU5GuiCatalog", "schema": SCHEMA, "exe_sha256": exe_sha,
        "steam_build": steam_build, "parser_reference_commit": COMMIT, "access_profile": access_profile,
        "coverage_manifest_sha256": evidence_digest,
        "summary": {"gui_files": len(files), "parse_refusals": len(files) - len(parsed),
                    "groups": groups, "window_candidate_coverage": dict(sorted(coverage.items())),
                    "window_candidates_by_phase": dict(sorted(Counter(row["phase"] for row in candidates).items())),
                    "window_candidates_with_repeated_identity": sum(row["ambiguous_identity"] for row in candidates),
                    "linked_evidence": sum("id" in row["coverage"] for row in rows),
                    "unlinked_evidence": len(unlinked)},
        "files": files, "rows": rows, "unlinked_evidence": unlinked,
        "runtime_verified_by_tool": False, "dll_admission": False,
    }


def markdown(report):
    labels = {"window_candidate": "Kandydaci na samodzielne okna", "embedded_panel": "Panele osadzone",
              "root_to_review": "Pozostałe deklaracje główne do przejrzenia", "auxiliary": "Deklaracje pomocnicze"}
    statuses = {"confirmed": "potwierdzona", "partial": "częściowa", "missing": "brak potwierdzony",
                "requires_recheck": "do ponownego potwierdzenia", "undocumented": "brak wpisu"}
    summary = report["summary"]
    build = report["steam_build"] or "nieustalony"
    lines = ["# Katalog deklaracji GUI EU5", "",
             f"Steam build `{build}`, EXE SHA256 `{report['exe_sha256']}`.", "",
             f"Pliki GUI: {summary['gui_files']}. Odmowy parsera: {summary['parse_refusals']}.",
             "„Brak wpisu” oznacza brak przypisanego dowodu w rejestrze projektu.",
             "Droga wejścia pochodzi z rejestru badań. Skróty z deklaracji wewnątrz panelu są w JSON.", "",
             "## Zakres obsługi powiązany z katalogiem", ""]
    linked = [row for row in report["rows"] if "id" in row["coverage"]]
    for row in sorted(linked, key=lambda row: row["coverage"]["title"]):
        coverage = row["coverage"]
        routes = " ".join(coverage["routes"]) or "Droga wejścia do ustalenia."
        lines += [f"- **{coverage['title']}** — {statuses[coverage['status']]}. {routes} "
                  f"`{row['source']}`, `{row['name'] or row['declared_type']}`."]
    lines += ["", "## Dowody bez jednoznacznego przypisania do pliku GUI", ""]
    for item in report["unlinked_evidence"]:
        lines.append(f"- **{item['title']}** — {statuses[item['status']]}. "
                     f"{' '.join(item['routes'])} (`{item['reason']}`).")
    lines += ["", "## Odmowy parsera", ""]
    for source, file in report["files"].items():
        if file["status"] == "refused":
            lines.append(f"- `{source}` (`{file['reason']}`).")
    for group in GROUPS[:-1]:
        lines += ["", f"## {labels[group]} ({summary['groups'][group]})", ""]
        selected = [row for row in report["rows"] if row["group"] == group]
        for area in ("main_menu", "in_game", "loading_screen", "other"):
            section = [row for row in selected if row["phase"] == area]
            if not section:
                continue
            lines += [f"### {area} ({len(section)})", ""]
            for row in sorted(section, key=lambda r: ((r["name"] or r["declared_type"]).lower(), r["id"])):
                anchor = "/".join((*row["parents"], row["name"] or row["declared_type"]))
                status = statuses[row["coverage"]["status"]]
                suffix = " (powtórzona kotwica)" if row["ambiguous_identity"] else ""
                lines.append(f"- `{anchor}` — `{row['source']}` — {status}{suffix}.")
            lines.append("")
    lines += ["", f"## Deklaracje pomocnicze ({summary['groups']['auxiliary']})", "",
              "Pełny wykaz deklaracji pomocniczych znajduje się w katalogu JSON."]
    return "\n".join(lines).rstrip() + "\n"

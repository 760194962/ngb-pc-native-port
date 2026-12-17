#!/usr/bin/env python3
"""Check upstream releases for Ninja Gaiden or shared loader changes and open GitHub issues."""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
import urllib.parse
from pathlib import Path
from typing import Any

DEFAULT_UPSTREAM = "akirahayabusa/xbox-og-ninja-x-doa-pc-native-port"
DEFAULT_REPO = "760194962/ngb-pc-native-port"
DEFAULT_BASELINE = "ninja-x-doa-v1.2.1"
DEFAULT_LABEL = "upstream-ng"

NG_FILE_PATTERNS = [
    re.compile(r"^loader/src/games/(ngb|ng04|ninja_gaiden)/"),
    re.compile(r"^loader/src/games/patch_sites\.h$"),
    re.compile(r"^seed/ninja_gaiden/"),
    re.compile(r"^README-Ninja-Gaiden(\.en)?\.md$"),
    re.compile(r"^tools/.*(ngb|ng04|x21|hurricane)"),
]
NG_FILE_EXCLUDES = [
    re.compile(r"^tools/ngb_checks\.ps1$"),
]

SHARED_FILE_PATTERNS = [
    re.compile(r"^loader/src/(d3d|kernel|net|input)/"),
    re.compile(r"^loader/src/audio/(?!soundtrack\.)"),
    re.compile(
        r"^loader/src/(build_profile|code_patch|fiber|frame_end|game_features|"
        r"game_load|image|nv2a_display|title_update|xbe|xthread)\.(cpp|h|inc)$"
    ),
    re.compile(r"^shared/(known_xbes\.inc|padlayout\.h|keynames\.(h|cpp)|sha256\.(h|cpp))$"),
]

BOILERPLATE_RE = re.compile(
    r"三个系列|两个系列|非官方 Windows 原生移植|unofficial native Windows port|three series|two series",
    re.IGNORECASE,
)
NOTE_HIT_RE = re.compile(
    r"忍龙|黑之章|忍龙\s*2004|Ninja Gaiden Black|Ninja Gaiden \(2004\)|NG2004|\bNGB\b|"
    r"所有游戏共用|七作共用|全部游戏共用|all seven|all games",
    re.IGNORECASE,
)
TAG_MARKER_RE = re.compile(r"<!--\s*upstream-watch-tag:([^\s>]+)\s*-->")


def run_gh(args: list[str], *, stdin_text: str | None = None) -> str:
    proc = subprocess.run(
        ["gh", *args],
        input=stdin_text,
        text=True,
        capture_output=True,
        encoding="utf-8",
    )
    if proc.returncode != 0:
        detail = proc.stderr.strip() or proc.stdout.strip() or f"exit code {proc.returncode}"
        raise RuntimeError(f"gh {' '.join(args)} failed: {detail}")
    return proc.stdout


def gh_api_json(endpoint: str, *, paginate: bool = False) -> Any:
    args = ["api"]
    if paginate:
        args.append("--paginate")
    args.append(endpoint)
    raw = run_gh(args).strip()
    if not raw:
        return [] if paginate else {}

    decoder = json.JSONDecoder()
    idx = 0
    items: list[Any] = []
    while idx < len(raw):
        while idx < len(raw) and raw[idx].isspace():
            idx += 1
        if idx >= len(raw):
            break
        obj, next_idx = decoder.raw_decode(raw, idx)
        if isinstance(obj, list):
            items.extend(obj)
        else:
            if not paginate:
                return obj
            items.append(obj)
        idx = next_idx
    return items


def fetch_upstream_releases(upstream: str) -> list[dict[str, Any]]:
    releases = gh_api_json(f"repos/{upstream}/releases?per_page=100")
    published = [r for r in releases if not r.get("draft")]
    # GitHub /releases returns newest created first; reverse to get oldest -> newest.
    published.reverse()
    return published


def fetch_seen_tags(repo: str, label: str, *, dry_run: bool) -> set[str]:
    encoded_label = urllib.parse.quote(label, safe="")
    try:
        issues = gh_api_json(
            f"repos/{repo}/issues?state=all&labels={encoded_label}&per_page=100",
            paginate=True,
        )
    except RuntimeError as exc:
        if dry_run:
            print(f"[WARN] Could not query existing issues ({exc}); continuing dry-run.", file=sys.stderr)
            return set()
        raise

    seen: set[str] = set()
    for issue in issues:
        body = issue.get("body") or ""
        for m in TAG_MARKER_RE.finditer(body):
            seen.add(m.group(1))
    return seen


def is_ng_file(path: str) -> bool:
    if any(p.search(path) for p in NG_FILE_EXCLUDES):
        return False
    return any(p.search(path) for p in NG_FILE_PATTERNS)


def is_shared_file(path: str) -> bool:
    return any(p.search(path) for p in SHARED_FILE_PATTERNS)


def find_note_hits(body: str) -> list[str]:
    hits: list[str] = []
    seen_lines: set[str] = set()
    for raw_line in body.splitlines():
        line = raw_line.strip()
        if not line:
            continue
        if BOILERPLATE_RE.search(line):
            continue
        if NOTE_HIT_RE.search(line):
            normalized = re.sub(r"\s+", " ", line)
            if normalized not in seen_lines:
                seen_lines.add(normalized)
                hits.append(line)
                if len(hits) >= 15:
                    break
    return hits


def format_file_list(files: list[str], limit: int = 40) -> list[str]:
    lines = [f"- `{path}`" for path in files[:limit]]
    if len(files) > limit:
        lines.append(f"- ... (+{len(files) - limit} more)")
    return lines


def build_issue_body(
    upstream: str,
    prev_tag: str,
    rel: dict[str, Any],
    level_label: str,
    ng_files: list[str],
    shared_files: list[str],
    note_hits: list[str],
    commits: list[dict[str, Any]],
) -> str:
    tag = rel["tag_name"]
    name = rel.get("name") or tag
    html_url = rel.get("html_url") or f"https://github.com/{upstream}/releases/tag/{tag}"
    published_at = rel.get("published_at") or rel.get("created_at") or "unknown"
    compare_url = f"https://github.com/{upstream}/compare/{prev_tag}...{tag}"

    lines = [
        f"<!-- upstream-watch-tag:{tag} -->",
        f"上游仓库 [`{upstream}`](https://github.com/{upstream}) 发布了新版本：**{name}**（`{tag}`）",
        "",
        f"- **发布时间**：{published_at}",
        f"- **Release 页面**：{html_url}",
        f"- **代码对比**：[`{prev_tag}...{tag}`]({compare_url})",
        f"- **相关性判定**：{level_label}",
    ]

    if ng_files:
        lines.extend(["", f"### 忍龙专属改动文件（{len(ng_files)}）"])
        lines.extend(format_file_list(ng_files))

    if shared_files:
        lines.extend(["", f"### 共用加载器 / 共享代码改动文件（{len(shared_files)}）"])
        lines.extend(format_file_list(shared_files))

    if note_hits:
        lines.extend(["", "### Release Notes 相关摘录"])
        for hit in note_hits:
            clean_hit = hit.lstrip("> ").strip()
            lines.append(f"> {clean_hit}")

    if commits:
        lines.extend(["", f"### 提交记录（共 {len(commits)} 条，最多显示前 25 条）"])
        for c in commits[:25]:
            sha7 = (c.get("sha") or "")[:7]
            subject = ((c.get("commit") or {}).get("message") or "").splitlines()[0].strip()
            lines.append(f"- `{sha7}` {subject}")
        if len(commits) > 25:
            lines.append(f"- ... (+{len(commits) - 25} more commits)")

    lines.extend(
        [
            "",
            "---",
            "本分支停留在独立忍龙启动器最终版 `v3.0.0`（`v3.0.0-fork1`），请人工判断是否需要回移相关修复；"
            "处理完毕或确认无需处理后直接关闭本 Issue 即可（不会重复创建）。",
        ]
    )
    return "\n".join(lines) + "\n"


def ensure_label(repo: str, label: str) -> None:
    run_gh(
        [
            "label",
            "create",
            label,
            "-R",
            repo,
            "--color",
            "1d76db",
            "--description",
            "Upstream Ninja Gaiden / shared loader changes to review",
            "--force",
        ]
    )


def create_issue(repo: str, title: str, label: str, body: str) -> str:
    out = run_gh(
        ["issue", "create", "-R", repo, "--title", title, "--label", label, "--body-file", "-"],
        stdin_text=body,
    )
    return out.strip().splitlines()[-1].strip()


def write_summary(rows: list[dict[str, str]], baseline: str) -> None:
    summary_path = os.environ.get("GITHUB_STEP_SUMMARY")
    if not summary_path:
        return
    lines = [
        f"## Upstream NG Check (baseline: `{baseline}`)",
        "",
    ]
    if not rows:
        lines.append(f"No upstream releases newer than `{baseline}`.")
    else:
        lines.extend(
            [
                "| Release | Verdict | NG files | Shared files | Note hits | Issue |",
                "|---|---|---:|---:|---:|---|",
            ]
        )
        for row in rows:
            lines.append(
                f"| `{row['tag']}` | {row['verdict']} | {row['ng']} | {row['shared']} | {row['notes']} | {row['issue']} |"
            )
    with Path(summary_path).open("a", encoding="utf-8") as fh:
        fh.write("\n".join(lines) + "\n")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--upstream", default=DEFAULT_UPSTREAM)
    parser.add_argument("--repo", default=os.environ.get("GITHUB_REPOSITORY") or DEFAULT_REPO)
    parser.add_argument("--baseline", default=DEFAULT_BASELINE)
    parser.add_argument("--label", default=DEFAULT_LABEL)
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args()

    releases = fetch_upstream_releases(args.upstream)
    tags = [r.get("tag_name") for r in releases]
    if args.baseline not in tags:
        raise RuntimeError(
            f"Baseline tag '{args.baseline}' was not found in the latest {len(releases)} upstream releases."
        )

    base_idx = tags.index(args.baseline)
    candidates = releases[base_idx + 1 :]
    if not candidates:
        print(f"No upstream releases newer than {args.baseline}")
        write_summary([], args.baseline)
        return 0

    seen_tags = fetch_seen_tags(args.repo, args.label, dry_run=args.dry_run)
    label_ensured = False
    summary_rows: list[dict[str, str]] = []

    prev_tag = args.baseline
    for rel in candidates:
        tag = rel["tag_name"]
        if tag in seen_tags:
            print(f"[SKIP] {tag}: already notified")
            summary_rows.append(
                {"tag": tag, "verdict": "already notified", "ng": "-", "shared": "-", "notes": "-", "issue": "-"}
            )
            prev_tag = tag
            continue

        compare = gh_api_json(f"repos/{args.upstream}/compare/{prev_tag}...{tag}")
        files = sorted(f["filename"] for f in compare.get("files", []) if f.get("filename"))
        commits = compare.get("commits", [])

        ng_files = [f for f in files if is_ng_file(f)]
        shared_files = [f for f in files if is_shared_file(f)]
        note_hits = find_note_hits(rel.get("body") or "")

        if ng_files or note_hits:
            level = "high"
            level_label = "高相关：忍龙专属改动或说明提及忍龙"
            title_tag = "忍龙相关"
        elif shared_files:
            level = "medium"
            level_label = "共用加载器变动（请确认是否影响忍龙）"
            title_tag = "共用底层变动"
        else:
            print(f"[SKIP] {tag}: no Ninja Gaiden or shared loader changes (compared to {prev_tag})")
            summary_rows.append(
                {"tag": tag, "verdict": "skipped", "ng": "0", "shared": "0", "notes": "0", "issue": "-"}
            )
            prev_tag = tag
            continue

        if args.dry_run:
            print(
                f"[DRY-RUN] WOULD NOTIFY {tag} ({level}): "
                f"ng={len(ng_files)} shared={len(shared_files)} notes={len(note_hits)}"
            )
            issue_ref = "dry-run"
        else:
            if not label_ensured:
                ensure_label(args.repo, args.label)
                label_ensured = True
            body = build_issue_body(
                args.upstream, prev_tag, rel, level_label, ng_files, shared_files, note_hits, commits
            )
            title = f"[上游变动] {tag}（{title_tag}）"
            issue_url = create_issue(args.repo, title, args.label, body)
            print(
                f"[NOTIFIED] {tag} ({level}): ng={len(ng_files)} shared={len(shared_files)} "
                f"notes={len(note_hits)} -> {issue_url}"
            )
            issue_ref = issue_url

        summary_rows.append(
            {
                "tag": tag,
                "verdict": level,
                "ng": str(len(ng_files)),
                "shared": str(len(shared_files)),
                "notes": str(len(note_hits)),
                "issue": issue_ref,
            }
        )
        prev_tag = tag

    write_summary(summary_rows, args.baseline)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

"""Print one Studio HQ Git snapshot. Read-only, with no board writes or fetches."""

import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time


def git(repo, *args, optional=False):
    env = os.environ.copy()
    for key in ("GIT_DIR", "GIT_WORK_TREE", "GIT_COMMON_DIR", "GIT_INDEX_FILE",
                "GIT_OBJECT_DIRECTORY", "GIT_ALTERNATE_OBJECT_DIRECTORIES"):
        env.pop(key, None)
    env.update(GIT_OPTIONAL_LOCKS="0", GIT_NO_LAZY_FETCH="1",
               GIT_TERMINAL_PROMPT="0", GCM_INTERACTIVE="Never")
    if args[0] != "ls-remote":
        # Older Git versions ignore GIT_NO_LAZY_FETCH in partial clones.
        env["GIT_ALLOW_PROTOCOL"] = ""
    command = ["git", "-C", str(repo), "-c", "core.fsmonitor=false", *args]
    try:
        result = subprocess.run(command, env=env, stdin=subprocess.DEVNULL,
                                stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                                check=True, timeout=30)
        return result.stdout.decode("utf-8", errors="replace")
    except (OSError, subprocess.SubprocessError):
        if optional:
            return None
        raise RuntimeError("Unable to read local Git metadata.") from None


def github_slug(url):
    match = re.fullmatch(
        r"(?:https?://(?:[^/@\s]+@)?github\.com/|git@github\.com:|ssh://git@github\.com/)"
        r"([a-z0-9-]+/[a-z0-9._-]+?)(?:\.git)?/?", url, re.ASCII | re.I)
    return match[1] if match else None


def origin(repo):
    url = git(repo, "remote", "get-url", "origin", optional=True)
    if not url:
        return None, False, {}
    refs = git(repo, "ls-remote", "--heads", "origin", optional=True)
    heads = {}
    for line in (refs or "").splitlines():
        sha, name = line.split("\trefs/heads/", 1)
        heads[name] = sha
    return github_slug(url.strip()), refs is not None, heads


def worktrees(repo):
    trees = {}
    for record in git(repo, "worktree", "list", "--porcelain", "-z").split("\0\0"):
        if not record:
            continue
        fields = {key: value for key, _, value in
                  (field.partition(" ") for field in record.split("\0"))}
        if "bare" in fields:
            continue
        path = Path(fields["worktree"])
        name = fields.get("branch", "(detached)").removeprefix("refs/heads/")
        status = git(path, "status", "--porcelain=v1", "-z", "--untracked-files=normal",
                     optional=True) if (path / ".git").exists() else None
        dirty = None if status is None else bool(status)
        trees.setdefault(name, []).append((path.name, dirty, fields.get("HEAD")))
    return trees


def distance(repo, local, remote, shallow):
    if not local or not remote:
        return None, None
    if local == remote:
        return 0, 0
    if not shallow:
        counts = git(repo, "rev-list", "--left-right", "--count",
                     f"{local}...{remote}", optional=True)
        if counts:
            return tuple(map(int, counts.split()))
    return None, None


def snapshot(repo, confirmed_push=None):
    head = git(repo, "symbolic-ref", "-q", "HEAD", optional=True)
    current = head.strip().removeprefix("refs/heads/") if head else None
    shallow = git(repo, "rev-parse", "--is-shallow-repository").strip() == "true"
    trees = worktrees(repo)
    local_heads = {}
    fmt = "%09".join(("%(refname:strip=2)", "%(objectname)", "%(committerdate:unix)",
                      "%(upstream:short)", "%(upstream:remotename)", "%(upstream:remoteref)"))
    for line in git(repo, "for-each-ref", "--format=" + fmt, "refs/heads").splitlines():
        name, sha, date, upstream, tracking, ref = line.split("\t")
        # For a renamed upstream, compare against the branch actually tracked on origin.
        target = ref.removeprefix("refs/heads/") if tracking == "origin" and ref else name
        local_heads[name] = (sha, int(date) * 1000, upstream or None, target)

    slug, online, remote_heads = origin(repo)
    rows = []
    for name in sorted(local_heads.keys() | remote_heads.keys() | trees.keys()):
        local, date, upstream, target = local_heads.get(name, (None, None, None, name))
        remote = remote_heads.get(target)
        for folder, dirty, worktree_head in trees.get(name, [(None, None, None)]):
            sha = worktree_head if name == "(detached)" else local
            ahead, behind = distance(repo, sha, remote, shallow)
            rows.append(dict(name=name, local=sha, remote=remote, upstream=upstream,
                             worktree=folder, dirty=dirty, ahead=ahead, behind=behind,
                             changedAt=date, subject=None))

    now = time.time_ns() // 1_000_000
    result = dict(repo=slug, checkedAt=now, remoteOk=online, current=current, branches=rows)
    if confirmed_push is not None:
        local = local_heads.get(confirmed_push)
        if not local or local[3] != confirmed_push or local[0] != remote_heads.get(confirmed_push):
            raise RuntimeError("Push confirmation requires matching local and origin heads.")
        result["push"] = dict(branch=confirmed_push, sha=local[0], at=now)
    return result


def compact(data):
    """Lossless short form for the original Studio HQ report text field."""
    rows = []
    for b in data["branches"]:
        remote = "=" if b["local"] and b["remote"] == b["local"] else b["remote"]
        upstream = 1 if b["upstream"] == "origin/" + b["name"] else b["upstream"]
        rows.append([b["name"], b["local"], remote, upstream, b["worktree"],
                     b["dirty"], b["ahead"], b["behind"], b["changedAt"]])
    return [1, data["repo"], data["checkedAt"], data["remoteOk"],
            data["current"], rows, data.get("push")]


def main():
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    parser.add_argument("--repo", type=Path, default=Path.cwd(), help="Git checkout (default cwd)")
    parser.add_argument("--compact", action="store_true", help="Short form for older Studio HQ sessions")
    parser.add_argument("--confirmed-push", metavar="BRANCH",
                        help="Git Manager only, after a verified same-name push to origin")
    args = parser.parse_args()
    try:
        data = snapshot(args.repo, args.confirmed_push)
        print(json.dumps(compact(data) if args.compact else data, separators=(",", ":")))
    except (RuntimeError, ValueError, KeyError) as error:
        # Never forward Git diagnostics, paths, credentials, or malformed ref contents.
        print(str(error) if isinstance(error, RuntimeError) else "Invalid Git metadata.",
              file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())

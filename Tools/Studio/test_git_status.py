"""Offline integration tests. Run python -B Tools/Studio/test_git_status.py."""

import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

if __package__:
    from .git_status import github_slug
else:
    from git_status import github_slug


class GitStatusTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        root = Path(temp.name)
        self.repo = root / "local"
        self.remote = root / "origin.git"
        self.env = {k: v for k, v in os.environ.items() if not k.startswith("GIT_")}
        self.env.update(GIT_CONFIG_NOSYSTEM="1", GIT_CONFIG_GLOBAL=os.devnull,
                        GIT_ALLOW_PROTOCOL="file", GIT_TERMINAL_PROMPT="0",
                        GIT_AUTHOR_NAME="Private Author", GIT_COMMITTER_NAME="Private Author",
                        GIT_AUTHOR_EMAIL="fixture@example.invalid",
                        GIT_COMMITTER_EMAIL="fixture@example.invalid")
        self.git("init", "--bare", "-b", "main", self.remote, cwd=root)
        self.git("init", "-b", "main", self.repo, cwd=root)
        (self.repo / "tracked").write_text("initial")
        self.git("add", "tracked")
        self.git("commit", "-m", "private subject")
        self.git("remote", "add", "origin", self.remote)
        self.git("push", "-u", "origin", "main")
        self.base = self.git("rev-parse", "HEAD")

    def git(self, *args, cwd=None):
        return subprocess.run(["git", *args], cwd=cwd or self.repo, env=self.env,
                              capture_output=True, check=True, text=True).stdout.strip()

    def collect(self, *args, fail=False):
        script = Path(__file__).with_name("git_status.py").resolve()
        run = subprocess.run([sys.executable, "-B", script, "--repo", self.repo, *args],
                             cwd=self.repo.parent, env=self.env, capture_output=True, text=True)
        for private in ("private subject", "Private Author", "fixture@example", "origin.git",
                        self.repo.parent.name, "private-file"):
            self.assertNotIn(private, run.stdout + run.stderr)
        if fail:
            self.assertNotEqual(run.returncode, 0)
            self.assertEqual(run.stdout, "")
            return
        self.assertEqual(run.returncode, 0, run.stderr)
        self.assertEqual(len(run.stdout.splitlines()), 1)
        data = json.loads(run.stdout)
        self.assertGreater(data[2] if "--compact" in args else data["checkedAt"], 10**12)
        return data

    @staticmethod
    def rows(data):
        return {row["name"]: row for row in data["branches"]}

    def test_compact_snapshot(self):
        data = self.collect("--compact", "--confirmed-push", "main")
        self.assertEqual(data[0], 1)
        self.assertEqual(data[5][0][:8], ["main", self.base, "=", 1, "local", False, 0, 0])
        self.assertEqual(data[6]["sha"], self.base)
        self.git("commit", "--allow-empty", "-m", "ahead")
        changed = self.collect("--compact")
        self.assertEqual(changed[5][0][2], self.base)
        self.assertNotEqual(changed[5][0][1], self.base)
        self.assertEqual(changed[5][0][6:8], [1, 0])

    def test_synced_and_explicit_confirmation(self):
        data = self.collect()
        self.assertTrue(data["remoteOk"])
        self.assertIsNone(data["repo"])
        self.assertEqual(data["current"], "main")
        self.assertNotIn("push", data)
        row = self.rows(data)["main"]
        self.assertEqual(row["upstream"], "origin/main")
        self.assertEqual((row["local"], row["remote"]), (self.base, self.base))
        self.assertEqual((row["ahead"], row["behind"]), (0, 0))
        self.assertIs(row["dirty"], False)
        self.assertEqual(row["changedAt"], int(self.git("log", "-1", "--format=%ct")) * 1000)
        self.assertIsNone(row["subject"])
        data = self.collect("--confirmed-push", "main")
        self.assertEqual(data["push"], dict(branch="main", sha=self.base, at=data["checkedAt"]))
        self.collect("--confirmed-push", "missing", fail=True)

    def test_worktrees_untracked_and_detached(self):
        linked = self.repo.parent / "other checkout"
        self.git("worktree", "add", "-b", "feature/new", linked)
        (linked / "private-file").write_text("secret")
        (self.repo / "tracked").write_text("unstaged")
        self.git("switch", "--detach")
        index = self.repo / ".git/index"
        before = index.stat().st_mtime_ns
        data = self.collect()
        self.assertEqual(before, index.stat().st_mtime_ns)
        self.assertIsNone(data["current"])
        rows = self.rows(data)
        self.assertIsNone(rows["main"]["dirty"])
        self.assertEqual(rows["(detached)"]["local"], self.base)
        self.assertIs(rows["(detached)"]["dirty"], True)
        row = rows["feature/new"]
        self.assertIs(row["dirty"], True)
        self.assertEqual(row["worktree"], linked.name)
        for field in ("upstream", "remote", "ahead", "behind"):
            self.assertIsNone(row[field])

    def test_graph_renamed_upstream_and_remote_only(self):
        self.git("branch", "alias", "--track", "origin/main")
        self.git("commit", "--allow-empty", "-m", "ahead")
        row = self.rows(self.collect())["main"]
        self.assertEqual((row["ahead"], row["behind"]), (1, 0))
        self.collect("--confirmed-push", "main", fail=True)
        self.git("push", "origin", "main", "main:refs/heads/published")
        self.git("switch", "alias")
        rows = self.rows(self.collect())
        self.assertIsNone(rows["published"]["local"])
        self.assertEqual(rows["published"]["remote"], rows["main"]["local"])
        row = rows["alias"]
        self.assertEqual(row["upstream"], "origin/main")
        self.assertEqual((row["ahead"], row["behind"]), (0, 1))
        self.git("commit", "--allow-empty", "-m", "diverged")
        row = self.rows(self.collect())["alias"]
        self.assertEqual((row["ahead"], row["behind"]), (1, 1))

    def test_no_fetch_and_no_stale_fallback(self):
        peer = self.repo.parent / "peer"
        self.git("clone", self.remote, peer)
        self.git("commit", "--allow-empty", "-m", "remote advance", cwd=peer)
        self.git("push", "origin", "main", cwd=peer)
        remote = self.git("rev-parse", "HEAD", cwd=peer)
        row = self.rows(self.collect())["main"]
        self.assertEqual(row["remote"], remote)
        self.assertIsNone(row["ahead"])
        self.assertIsNone(row["behind"])
        self.assertEqual(self.git("rev-parse", "origin/main"), self.base)
        with self.assertRaises(subprocess.CalledProcessError):
            self.git("cat-file", "-e", remote)
        self.git("remote", "set-url", "origin", self.repo.parent / "missing.git")
        data = self.collect()
        self.assertFalse(data["remoteOk"])
        self.assertIsNone(self.rows(data)["main"]["remote"])
        self.collect("--confirmed-push", "main", fail=True)

    def test_same_name_without_upstream_and_no_origin(self):
        self.git("branch", "--unset-upstream")
        row = self.rows(self.collect())["main"]
        self.assertIsNone(row["upstream"])
        self.assertEqual(row["remote"], self.base)
        self.assertEqual((row["ahead"], row["behind"]), (0, 0))
        self.git("remote", "remove", "origin")
        data = self.collect()
        self.assertFalse(data["remoteOk"])
        self.assertIsNone(self.rows(data)["main"]["remote"])

    def test_github_slug_omits_credentials(self):
        for url in ("https://user:private@github.com/org/repo.git", "git@github.com:org/repo.git",
                    "ssh://git@github.com/org/repo"):
            self.assertEqual(github_slug(url), "org/repo")
        self.assertIsNone(github_slug("https://github.com.invalid/org/repo"))


if __name__ == "__main__":
    unittest.main()

# One checkout for THALOS One

The Studio Lead coordinates the shared Unreal checkout. One Git Manager runs all Git writes. Start with [Handover](Handover.md) and [rules 7–10](Rules.md#git-manager). Record the topic, owner, branch, affected maps and files in Studio HQ before editing.

| Branch | Purpose | When to finish |
| --- | --- | --- |
| `main` | Latest accepted, playable baseline | Keep it available for the next task |
| `test/<topic>` | A trial such as `test/ledge-grip` | Record the verdict and the tested commit |
| `feature/<topic>` | A planned addition | Verify and obtain player-facing approval |
| `fix/<topic>` | A targeted repair | Retest the affected behavior and verify approval |

Use one branch per topic. Reuse an existing branch for revisions. Independent contributors can edit reserved files on the same active branch. A branch switch changes files for everyone in the checkout. Queue requests for other branches until the current writers hand off. Never copy a project to work around that queue.

## Start or resume

Save work and close Unreal, Blender and other writers that hold changed assets. Check for running builds. Confirm the checkout is clean, including new files, and the previous handoff is verified. Protect any important ignored files outside the checkout. Git does not preserve unsaved edits, ignored saves, review captures or generated builds.

Run these commands from the game root. Check each result before continuing. Stop on errors, unexpected files or divergence. Verify both origin URLs and current repository visibility against the director's approved destination.

```powershell
git status --short --branch --untracked-files=all
git worktree list
git remote -v
git fetch --prune origin
git branch -vv
git branch --all --merged origin/main
git lfs version
```

For a new trial, substitute the agreed topic throughout.

```powershell
git switch main
git merge --ff-only origin/main
git switch -c test/ledge-grip
```

For an existing trial, use `git switch test/ledge-grip` if local. If only GitHub has the branch, use `git switch --track origin/test/ledge-grip`. Then check local and remote history. Reconcile any local-only commits with the owner. For a branch that is equal or behind, run the following.

```powershell
git merge --ff-only origin/test/ledge-grip
git lfs pull origin
git lfs fsck --objects HEAD
git status --short --branch
```

Confirm HEAD matches the intended remote revision. Load the relevant map and dependencies. Rebuild the editor module after C++ changes. An old packaged game can still launch the previous revision, so rebuild it before a packaged test. Never use a hard reset, force checkout or clean command to switch tasks.

## Checkpoint and verify

Check at least every 30 minutes while editing, at milestones, before risky edits, before playtest, before a switch or handoff, after acceptance and at session end. Push the first reviewed checkpoint promptly. If nothing changed, skip the push. Review incomplete work on its topic branch and describe any untested or broken behavior in Studio HQ. Do not schedule blanket commits of local changes.

Inspect tracked, untracked and staged paths, linked World Partition actors, materials, sources and binary assets. Protect private files and credentials on every branch of the public repository. Stage the reviewed paths explicitly. Check that the selected branch is still the assigned branch. The following example assumes the intended files are already staged.

```powershell
git diff --cached --stat
git diff --cached --check
git diff --cached
git lfs status
git commit -m "Test grip duration on the Workshop ledge"
git lfs fsck HEAD
git push -u origin test/ledge-grip
git rev-parse HEAD
git ls-remote --heads origin refs/heads/test/ledge-grip
git lfs push --dry-run origin HEAD
git status --short --branch --untracked-files=all
```

Confirm the normal LFS pre-push hook succeeded, both commit IDs match and no uploads remain. A dry run alone cannot prove that a remote object can be downloaded. If needed, verify the specific object by fetching it into temporary LFS storage. Keep the checkout in place if work is unsaved, unreviewed or missing remotely. Record the branch, verified commit, checks, next owner and outstanding work. Follow rule 9 for the Studio HQ Git snapshot.

## Finish a topic

The Git Manager integrates the tested commit after the required approval. If main advanced, resolve conflicts on the topic branch with the file owners and retest the combined state. Treat binary assets and external actor sets as coordinated units. Never automatically choose one side of a binary conflict.

Return to main for the next independent task. Verify the merged commit on GitHub and retain milestone tags. Mark finished topics as merged in the handoff. Review outstanding branches at intake and handoff, including local-only commits, missing upstreams and owners. Retire a branch only after confirming its work is preserved and removal is authorized. Keep an unmerged experiment available until its owner decides what to do.

## Local defaults

These settings are per checkout. They prevent accidental pull merges, prune obsolete remote-tracking references on fetch and protect against pushing to a differently named upstream. Pruning leaves live GitHub branches and local branches intact.

```powershell
git config --local pull.ff only
git config --local fetch.prune true
git config --local push.default simple
```

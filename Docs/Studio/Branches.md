# Branches and temporary worktrees for THALOS One

The Studio Lead coordinates the shared Unreal checkout. One Git Manager runs all Git writes. Start with [Handover](Handover.md) and [rules 7–10](Rules.md#git-manager). Record the topic, owner, branch, affected maps and files in Studio HQ before editing.

| Branch | Purpose | When to finish |
| --- | --- | --- |
| `main` | Latest accepted, playable baseline | Keep it available for the next task |
| `test/<topic>` | A trial such as `test/ledge-grip` | Record the verdict and the tested commit |
| `feature/<topic>` | A planned addition | Verify and obtain player-facing approval |
| `fix/<topic>` | A targeted repair | Retest the affected behavior and verify approval |

Use one branch per topic. Reuse an existing branch for revisions. Independent contributors can edit reserved files on the same active branch. A branch switch changes files for everyone in the checkout. Keep one permanent checkout. Take turns for sequential work. For simultaneous work on different branches use temporary linked worktrees. Never clone or copy the project for a task.

## Parallel work

At intake and handoff, compare `git worktree list --porcelain` with open Studio HQ assignments. Follow up on leftovers. The Git Manager checks free space for assets and builds, then records task, branch, folder label, base commit, file reservations and cleanup owner in HQ. Reserve each map, Blueprint, binary asset and affected external actor set for a single writer across all branches.

After the origin checks below, use a short sibling path and a unique branch. Example for a new task based on verified, accepted origin/main:

```powershell
git worktree add --no-track -b feature/grip ../worktrees/grip origin/main
git worktree list --porcelain
git -C ../worktrees/grip lfs pull origin
git -C ../worktrees/grip lfs fsck --objects HEAD
git -C ../worktrees/grip status --short --branch
```

For an existing local branch use `git worktree add ../worktrees/grip feature/grip` only if free. Verify the base, branch and path before editing. Open the .uproject from the assigned folder. Keep Saved, Intermediate and Binaries separate. Queue builds that compete for a tool lock. Apply checkpoint checks to every active branch from its own folder. One Git Manager coordinates all Git writes.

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

Return to main for the next independent task. Verify the merged commit on GitHub and retain milestone tags. Mark finished topics as merged in the handoff. Review outstanding branches at intake and handoff, including local-only commits, missing upstreams and owners. Retire completed topic branches using the checks below. Keep an unmerged experiment available until its owner decides what to do.

## Remove temporary worktrees after merge

As part of integration, the Git Manager gets the owner's release, closes related editors and builds, then runs the checks from the permanent checkout. Match the absolute path and branch to the HQ registration. Never remove the permanent checkout.

```powershell
git fetch --prune origin
git worktree list --porcelain
git ls-remote --heads origin refs/heads/main refs/heads/feature/grip
git -C ../worktrees/grip rev-parse HEAD
git merge-base --is-ancestor feature/grip origin/main
git -C ../worktrees/grip status --porcelain=v1 --untracked-files=all --ignored
```

Check each exit code. Require matching remote and fetched main, matching topic HEAD and published tip, successful ancestry check and empty status. Stop on missing, locked or unexpected paths, unresolved uploads, squash merges without proven ancestry or any local files. Preserve unique saves, captures and sources in the private archive. Clear only approved rebuildable outputs. Repeat checks after resolving blockers.

Once verified, immediately run `git worktree remove ../worktrees/grip`. Confirm the entry is gone from `git worktree list --porcelain` and `Test-Path -LiteralPath ../worktrees/grip` returns false. Record the merged SHA and cleanup result in HQ before closing the task. If blocked, record the reason, owner and next check, then retry at handoff or next intake. Never force removal, unlock, delete folders manually or substitute pruning. Then retire the finished branch.

## Retire merged topic branches

The Git Manager removes completed `feature/`, `fix/` and `test/` branches locally and on GitHub as part of handoff, even when no temporary worktree was needed. Preserve main, the default branch, protected or long-lived branches and all tags.

1. Confirm the topic is finished with its owner. Check Studio HQ, open pull requests, dependent work and all worktrees. Never delete an active or checked-out branch. Verify the destination, clean main checkout, LFS uploads and milestone tags.
2. Fetch origin and compare live GitHub heads with local heads and tracking refs. Require matching main commits and matching topic commits. Record both full commit IDs in HQ. Run `git merge-base --is-ancestor <topic-sha> <main-sha>` and require exit code zero. Confirm `git rev-list --count <main-sha>..<topic-sha>` returns zero. Stop on any uncertainty, including squash or rebase without proven ancestry.
3. Delete only the named remote topic using its verified SHA as an explicit lease. For example, with the recorded full ID in $tip, run `git push --force-with-lease=refs/heads/feature/grip:$tip origin :refs/heads/feature/grip`. The lease guards deletion against new commits. Never overwrite history. Verify remote removal and unchanged main before rechecking the local tip and running `git branch -d -- feature/grip` from main. Never use forced local deletion.
4. Verify local and remote branch lists, unchanged main and tags, and continued reachability of each recorded commit. Refresh the HQ Git snapshot and report results. If a check fails, stop, preserve remaining refs and assign follow-up. Never delete by age or by a wildcard.

## Local defaults

These local repository settings are shared by linked worktrees. They prevent accidental pull merges, prune obsolete remote-tracking references on fetch and protect against pushing to a differently named upstream. Pruning leaves live GitHub branches and local branches intact.

```powershell
git config --local pull.ff only
git config --local fetch.prune true
git config --local push.default simple
```

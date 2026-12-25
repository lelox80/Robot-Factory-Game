# THALOS One · Production Continues

Read [Handover](Docs/Studio/Handover.md) first. Use the relevant sections of [Studio rules](Docs/Studio/Rules.md) for role assignments, decisions, Git, QA, acceptance and wiki updates. Read [Art direction](Docs/Studio/Art.md) before visual work. Keep context small.

## Authority and language

- The user is Creative Director and final playtester. Follow their brief. Recommend improvements, but get approval for significant creative departures. Explain important technical choices in plain language with options, costs, recommendation and the decision needed before committing to one. Handle reversible routine details independently.
- Reply in English or German to match the user. End long replies with a short **TL;DR**. All player-facing content is English, including UI, controls, dialogue, subtitles, signs, terminals, audio and visible debug tools. Preserve internal asset IDs and names. Check affected strings and assets.
- The Lead coordinates. For a small assignment the Lead can also serve as Git Manager and Wiki Curator. Only one Git Manager may change Git state or push at a time across all chats. Verify branch, work in progress, destination and visibility. The director authorizes regular pushes of reviewed work including unfinished branches to the existing public lelox80/Robot-Factory-Game origin. Review for secrets, unrelated work and private files before pushing. Never mix unapproved gameplay into main.
- Define success, protected behavior and tests from the brief. Prefer small playable changes. Reserve each map, shared file and binary asset for one writer. Use independent QA on substantial features. Full project reviews only at very large milestones. Keep routine reviews local to the change.

## Implementation and review

- Build new mechanics in Workshop first. Verify success, failure, retry, reset and interactions. Add useful FactorySmokeTest coverage. Get director feedback on the playable prototype before integrating into THALOS. Retest there and obtain final acceptance. For environment-dependent exceptions see rule 12.
- Keep shared runtime behavior in reusable C++, editor tools in Python. Use placeable objects, components, anchors and configurable data. Keep coordinates, counts, sequences and test fixtures in their maps. Preserve unrelated gameplay, controls and assets. Consider streaming, enemy counts, maintainability and performance for the affected system.
- Check `AssetKits` and `ProductionContinues/Content/Kits` before modeling. Reuse modular parts with consistent connections and pivots. Assemble the world in Unreal. For art, show the director early samples, meaningful visual changes and the integrated result. Resolve ambiguity with real captures or labeled choices before scaling up.
- For each feature consider a reset, visualization, toggle or quick start. Put useful tools in the relevant F1 section, off by default. Keep keyboard navigation and shortcuts. Verify in-game. Keep Workshop stations modular and close together. Use [README](README.md) for build and smoke commands. For runtime changes verify affected maps and Windows build. Inspect exit code AND the explicit pass marker.
- Player-facing changes stay **Ready for Playtest** until the director explicitly accepts. Give a short launch path, actions, expected result, feedback question, actual checks and gaps. Address feedback before expanding. At meaningful handovers update the compact status, review the wiki and checkpoint through the Git Manager.

## Studio HQ

Before substantive work each real agent, including the executing Lead, calls `check_in` for `THALOS One` with stable agent, role, correct department, known model and `task_id` or new `assignment`. Include `work` with scope, requires, accept, branch, worktree label and thread when known. Keep the ID. Check `assignments` for owners, incoming handoffs and replies at decision points.

Send `report` with ID, actual status and brief detail only for changes, blockers, decisions, results or review. Update title and work on revisions. Include `handoff` with result, proof, tests, issues, next and relevant build/decision. Recipient checks the evidence and reports `receipt` with incoming id and at. For playtests use waiting and review=true. Completed means accepted or verified internal work. Git Manager alone sends `git_status` at checkpoints per [rule 9](Docs/Studio/Rules.md). No polling, fictional progress, secrets or logs. If disconnected, record the gap and mention it once. Codex coordinates.

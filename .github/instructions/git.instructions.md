---
name: Git Workflow Rules
description: Standard commit, push, and merge workflow for dev -> main
applyTo: "**/*"
---
# Git Instructions

Use this workflow for normal repository updates unless a task explicitly asks for a different git strategy.

## Branch Strategy

- Do feature and documentation work on `dev`.
- Keep `main` as the stable branch.
- Merge `dev` into `main` only after verification and a clean commit on `dev`.

## Standard Workflow (dev -> main)

1. Confirm current state:
   - `git branch --show-current`
   - `git status --short`
   - `git remote -v`
2. Review diffs before staging:
   - `git diff --stat`
   - `git diff --name-only`
3. Stage only intended files (avoid accidental local/editor config):
   - `git add docs src platformio.ini` (or specific paths)
4. Commit on `dev` with a clear message:
   - `git commit -m "<type>: <summary>"`
5. Push `dev`:
   - `git push origin dev`
6. Merge to `main`:
   - `git checkout main`
   - `git merge dev`
7. Push `main`:
   - `git push origin main`
8. Return to working branch:
   - `git checkout dev`

## Commit Scope Rules

- Keep commits focused by topic (for example: docs-only, firmware-only, wiring diagrams).
- Do not include unrelated untracked files (for example local editor settings) unless explicitly requested.
- If generated artifacts are committed (for example `.png` and `.svg` diagrams), commit their source files in the same commit.

## Verification Before Merge

- Firmware changes:
  - `pio run --environment esp32dev`
- Docs/diagram changes:
  - Confirm files exist and render correctly in `docs/diagrams/`.
- Confirm `git status` is clean except for intentionally untracked local files.

## Safety Rules

- Never use destructive history rewrites on shared branches.
- Never use `git reset --hard` or forced pushes unless explicitly approved.
- Prefer fast-forward merges where possible to keep history simple.

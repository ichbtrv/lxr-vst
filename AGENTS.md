<!--
  Written once by ichbtrv-init. It is yours now; the CLI never touches it again.
  - Replace every TODO(maintainer) from what the code confirms. Delete any section that doesn't apply.
  - Keep it short. Every line should prevent a mistake an agent would otherwise make.
-->

# Lexy II

A personal VST3/AU drum machine plugin built from the LXR-02 desktop firmware. The repo is named lxr-vst; the product is Lexy II.

What it is, who it's for, and the principles behind it: [`docs/PROJECT.md`](./docs/PROJECT.md).

## What makes Lexy II special?

It is the LXR-02's own engine, not a re-creation of it. The only user is the maintainer.

### 1. Sound like the hardware

Never edit `engine/firmware/`. It is a byte-identical copy of upstream. Fix desktop differences in `engine/shim/` or `engine/host/`. Don't "improve" the DSP, retune it for other sample rates, or port it to C++.

### 2. Read the hardware's files

Kits, patterns and globals come from a card folder through the firmware's own preset code. Don't add a parallel preset format.

### 3. Surfaces

VST3, AU and Standalone for Apple Silicon macOS, all from one JUCE target. No Windows, Linux or Intel builds: x86 changes the sound (see the architecture traps).

## A note from the maintainers

Prefer simple systems and software that feels obvious. Don't preserve complexity just because it exists, and don't add machinery because it looks impressive. Understand the real constraint, then build the smallest thing that makes the correct behavior unsurprising. Measure twice, cut once — and YAGNI. Fight scope creep.

The rest of this document is good defaults, not hard rules. The developer's instructions override anything here.

## Terminology

- **you** = the agent reading this file. **we / maintainers** = the developer, ichbtrv. **user** = the same person, using the plugin in a DAW.
- Domain terms: [`docs/internals/00_glossary.md`](./docs/internals/00_glossary.md). This is the only glossary. Never create a root `GLOSSARY.md`, even if a tool defaults to one.

## Ways to hurt yourself

1. **Don't run `flash` or `flash_full` from `lxr-desktop-app-main/`.** They write to real hardware, and `flash_full` overwrites the bootloader. Nothing here needs flashing.
2. **Don't edit `engine/firmware/` or `lxr-desktop-app-main/`.** One is the upstream copy the plugin compiles, the other is the git-ignored upstream project it came from. Changes go in `engine/shim/` or `engine/host/`.
3. **Don't point the plugin at the real SD card.** The firmware's preset code writes to the card folder. Use a copy.
4. **Don't use "LXR" or "Erica Synths" as a product name.** They are trademarks the GPL doesn't cover. See [`docs/PROJECT.md`](./docs/PROJECT.md#licence-and-naming).

## Git rules

Local git hooks in `.githooks/` enforce these. They are managed by `ichbtrv-init`; don't edit them.

- **Check the hooks are on.** Run `git config core.hooksPath`. If it prints nothing, run `git config core.hooksPath .githooks`. Never use `--global`.
- **Never commit to a protected branch** (`main`, `master`). Work on a branch.
- **Conventional commits:** `type(scope)!: subject`, subject of 72 characters or fewer. Types: `feat`, `fix`, `docs`, `refactor`, `perf`, `test`, `build`, `ci`, `chore`, `revert`. Example: `feat(auth): remember the last used login method`.
- **Never bypass the hooks.** No `--no-verify`, no unsetting `core.hooksPath`. If a hook blocks you, fix the cause or ask the developer.
- **Never push, open a PR, or merge** unless the developer asks.

## Definition of done: hit every surface

The most common defect is a change that works on the path you tested and is missing everywhere else. Before calling work done, walk this list and say which entries applied:

- **Entry points.** Host MIDI (notes, CCs), host transport, the editor (card folder), and saved plugin state.
- **Clients / platforms.** VST3, AU and Standalone share `plugin/` and `engine/`. Build all three.
- **Reverse states.** Every way in needs a way out and a way to see it (enable/disable, open/close). A one-way door is a bug.
- **Docs.** Check whether the change makes existing guidance inaccurate. See [Documentation](#documentation).

## Dev servers and test data

See [`docs/operations/00_development.md`](./docs/operations/00_development.md) for setup, ports, and seeding. Agent-specific rules:

- **Process lifecycle:** Start dev servers and builds from your own shell so they exit with your session. Never detach (`nohup`, `setsid`, `tmux`, etc.) unless asked.
- **Stopping processes:** Kill only a PID you captured at spawn or the confirmed owner of your port. Never kill by name/pattern.
- **Test data:** Card folders are copies of the LXR's SD card. Copy them, never symlink.

## Verifying

- `cmake --build build -j && ctest --test-dir build --output-on-failure`. CI runs the same on every push to `main` and every PR.
- Follow [`docs/internals/02_testing.md`](./docs/internals/02_testing.md) for what to test and how to prove a bug fix (a test that fails before the fix). No sleeps or polling in tests.

## Pull requests

- Never open a PR unless the developer explicitly asks.
- Conventional commit titles in plain language: `fix(web): new threads no longer spike CPU`.
- Body: the problem in a sentence or two, then how you fixed it.
- One request is one PR. Split only when asked.

## Documentation

Most code changes don't need a docs change. Agents can read the code.

- **When a doc needs updating:** the change makes something a doc says untrue, or adds a decision or trap a maintainer would get wrong without being told.
- `docs/internals/` is for architectural decisions and their reasons, cross-component constraints, and traps that are hard to discover from source. Don't enumerate fields, constants, or file catalogs, narrate control flow, or append PR summaries.
- When a documented decision changes, **rewrite or remove the old text**. Don't append a second account.
- `docs/user/` is task-focused user help in the product's voice. `docs/operations/` holds maintainer setup, release, and debugging runbooks. Decisions with lasting consequences get an ADR in [`docs/internals/adr/`](./docs/internals/adr/README.md).
- All links between docs are **relative repo paths**. Never link to a doc that doesn't exist.

### The docs map

[`docs/docs-map`](./docs/docs-map) links code to the docs that describe it, one rule per line: `<shell glob> <doc path>`, e.g. `src/server/* docs/internals/04_server.md`. `*` also matches `/`.

- The commit hook **blocks** a commit that stages a file matching a rule without also staging that rule's doc.
- Update the doc. If the change truly doesn't affect it, add a trailer to the commit message saying why: `Docs-Skip: rename only, no behavior change`.
- Every new `docs/internals/NN_*.md` needs a docs-map entry for the code it describes, and a row in [Internal docs by area](#internal-docs-by-area).

## Creating the project docs

If a doc linked here is still a skeleton, fill it **from the actual code** before working in that area. Never invent behavior.

1. **Read first.** Skim the relevant code, scripts, configs, and CI files. Only write what you confirmed.
2. **Mark unknowns.** If you can't confirm something, write `TODO(maintainer): <question>` instead of guessing.
3. **Link to source,** don't copy it.
4. **Tell the developer** which docs you filled and list the open `TODO(maintainer)` items in your hand-back message.

Add more `docs/internals/NN_<area>.md` files only when an area has decisions or traps the code can't show. Number them sequentially. Start from this shape:

```md
# Area name

One or two sentences: what this area is responsible for.

## Key decisions

- **Decision** — why. See [`path`](../../path).

## Constraints & traps

- Something a maintainer would get wrong without being told.
```

## Plans and work artifacts

- Don't commit implementation plans, research notes, or scratch files.

## Where code lives

- `engine/firmware/` — unmodified upstream engine sources. Read [ADR 0001](./docs/internals/adr/0001-compile-firmware-unchanged.md).
- `engine/shim/`, `engine/host/` — desktop stand-ins for the hardware and the engine's C API. Read [`01_architecture.md`](./docs/internals/01_architecture.md).
- `engine/tools/` — render tool and tests.
- `plugin/` — the JUCE processor and editor.
- `.github/workflows/` — CI and releases. Read [`01_release.md`](./docs/operations/01_release.md).
- `lxr-desktop-app-main/` — git-ignored upstream firmware project, kept outside the repo as the reference.

### Internal docs by area

Read the matching doc before changing code in that area.

| Area              | Read first                                                      |
| ----------------- | --------------------------------------------------------------- |
| Project           | [`PROJECT.md`](./docs/PROJECT.md)                               |
| Vocabulary        | [`00_glossary.md`](./docs/internals/00_glossary.md)             |
| Architecture      | [`01_architecture.md`](./docs/internals/01_architecture.md)     |
| Testing           | [`02_testing.md`](./docs/internals/02_testing.md)               |
| Scripts           | [`03_scripts.md`](./docs/internals/03_scripts.md)               |
| Local development | [`00_development.md`](./docs/operations/00_development.md)      |
| Releasing         | [`01_release.md`](./docs/operations/01_release.md)              |

## Taste

- Complexity belongs at the boundaries. Core logic stays pure, UI stays dumb.
- Inferred types over annotations. `any` is the enemy.
- Default to no comment. Write one only for a constraint, external quirk, or invariant the code can't show.
- The engine is reached only through `lexy_engine.h`. The plugin never includes firmware headers.
- The audio thread doesn't allocate or touch files. Engine reboots (card folder changes) happen with processing suspended.
- If a rule here fights the task in front of you, say so loudly and get a human sign-off before breaking it.

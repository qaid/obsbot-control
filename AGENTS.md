# AGENTS.md

Guidance for any AI agent working in this repo (Claude Code, Codex, others). Single source of truth: `CLAUDE.md` imports this file, so edit here, not there.

## Session start-up

At the start of a session, read `codemap.md`. It describes how the project is built and how the pieces fit together, with `file:line` pointers to the CLI, the one-file GUI, the build scripts, and the vendored frameworks. Read it before you start work so you know where things live. If a change moves the pieces around, update `codemap.md` to match.

## What this project is

`obsbot-control` controls an **OBSBOT Meet 2** webcam on macOS using only open-source code: no OBSBOT Center, no vendor SDK, no account. The camera is a standard UVC device; the app talks the UVC control protocol directly through the vendored [VVUVCKit](https://github.com/mrRay/VVUVCKit) framework, and mic controls via CoreAudio.

Two deliverables:
- **`obsbot` CLI** — `main.m`, built by root `./build.sh`.
- **OBSBOT Control** — a SwiftUI/AppKit menu-bar agent app, `gui/ObsbotApp.swift`, built by `gui/build.sh`.

See `README.md` for the feature list, controls table, and usage. Do not restate those here; read the file.

## Hard rules

- **No network calls, ever.** Privacy is the whole point of this project: it exists because the user distrusts OBSBOT's cloud vendor software. Nothing may talk to a server, phone home, or require an account. If a task seems to need the network, stop and ask.
- **Commit and push only when the user asks.** Work is local-first; the user reviews before every commit. Never push unprompted.
- **Do not edit `vendor/`.** VVUVCKit and USBBusProber are vendored third-party frameworks, redistributed under their original license.

## Layout

```
main.m          the CLI
build.sh        clang build for the CLI -> ./obsbot
gui/            OBSBOT Control.app: SwiftUI/AppKit menu-bar app + its build.sh
design/         app icon: appicon.svg (source), make-icon.sh, AppIcon.icns
vendor/         VVUVCKit + USBBusProber frameworks (do not edit)
```

## Building

- CLI: `./build.sh` (needs Xcode command-line tools; frameworks are vendored, no download).
- GUI: `cd gui && ./build.sh`; add `--install` to also copy the app to `/Applications`. Plain `swiftc`, no Xcode project. Target `arm64-apple-macos13.0`, bundle id `design.constellation.obsbot-control`, `LSUIElement` agent app.

The commands are the source of truth; if they change, the scripts change, not this file.

## Conventions and gotchas

- **The GUI is one file** (`gui/ObsbotApp.swift`). When adding a settings toggle, match the existing `keepMicLiveDuringCalls` pattern: a `@Published` model property + a setter + a `Toggle` using `ApertureToggleStyle`. Exception: state whose truth lives outside the app (e.g. login-item status from `SMAppService`) reads that source on `.onAppear`, not UserDefaults.
- **Visual direction is "Aperture":** warm charcoal ground with brass/amber accents, photographic. Keep new UI within that palette (`Aperture.*` tokens in the GUI file).
- **The OBSBOT mic only passes audio while a video stream is open.** The "keep mic live" toggle works around this by holding a background camera stream. If you touch mic behavior, account for this.
- **App icon** is generated from `design/appicon.svg` via `design/make-icon.sh` (needs `cairosvg`), but `design/AppIcon.icns` is committed, so a normal build needs no rasterizer. Only regenerate when the icon changes.

## Model routing (which agent does what)

The user is a solo founder: product/design strong, engineering-beginner. Explain infra/security/mobile more; assume product and UX judgment.

- **Taste-critical or user-facing work** (UI, icon, copy, API shape): use a high-taste model. First taste-critical build of a thing can use the strongest available; iteration on the GUI goes to a mid-tier fast model (Sonnet), not the ceiling.
- **Bulk/mechanical work** (clear-spec implementation, migrations, data): cheapest capable model (Codex / gpt-5.6-sol).
- **Reviews:** an independent perspective is worth more than the model that wrote the code.
- If you (the session model) are an expensive orchestrator tier, delegate the code-writing and spend your turn on planning, briefing, review, and integration.

## Managed by Constellation

The Constellation orchestrator is a T3 thread on the Mac. It routes work for every Constellation Design project to the orchestrator thread of that project, and relays decisions to the operator. When you are this project's orchestrator, this section applies to you.

1. **How to tell.** A message from Constellation starts with `From Constellation.` (RQ7, 2026-12-12; change here if it fails). The message gives `Mac thread <thread id>` as your report address. It changes when Constellation is replaced, so always use the id in the latest Constellation message, never a stored one.
2. **Report back at the end of every turn in which a state changed, whatever started the turn**: a Constellation message, the operator, a worker notification, or a compaction (operator, D267, 2026-11-03). A state change is: done, blocked, a question or card for the operator, a card result, a worker that failed or stopped, a merge or a deploy. Never end a turn to wait for background work without a report that says what you wait on and when you expect it. Your last action is `t3_thread_send` to the report address, with `mode: "queue"`, and the `environmentId` of the Mac (`e7f36524-5639-4042-89d8-4fa255e1411d`) when you run on another machine. Only this message wakes Constellation: T3 does not tell it when your turn ends. Send it also when the turn ends blocked or failed. On agent-box, this send to the Mac fails (link access, `t3-ops` trap T15). There, write the report as the last message of your turn instead, starting with "Report for Constellation". Constellation reads your thread from the Mac.
3. **Report message content.** First line: `Done`, `Blocked`, or `Urgent`, then the item code from the brief. Then: decisions for the operator and operator actions, each with an existing ledger code (such as D29 or A5) or with no code: Constellation assigns new D- and A-codes, so do not number them yourself. Give each decision options O1..On, impact, consequence, undo, and your recommendation. End with short status lines. Put the full detail in your own thread; keep the report under 40 lines.
4. **The operator can talk to you directly.** Follow the operator's word. In your next report, say what the operator decided, so that Constellation updates its ledger.
5. **Ownership.** You own all work in this project: investigation, workers, reviews, merges under the project's rules. Do not hand ownership to another thread. Constellation does not do your project's work and does not take over your workers.
6. **Limits stay yours.** This section adds no permissions. The project's own rules on merges, deploys, production writes, and issues (`create-issue`) still apply.

# Ideas from xplr

## What it is

- **Maintainer:** Arijit Basu (`sayanarijit`). **Language:** Rust
  core; Lua for config/plugins via embedded **LuaJIT** (`mlua`
  with `luajit` feature in `Cargo.toml`, read this run).
  **Licence:** MIT (GitHub API `spdx_id`, checked 2026-12-19).
  **Status:** maintenance mode — v1.0 declared cleanup with no v2
  planned per survey/official docs; v1.2.2 reported 2026-10-25;
  pushed 2026-11-17 (GitHub API).
- **Repo:** <https://github.com/sayanarijit/xplr>; docs
  <https://xplr.dev/> (mdBook sources in repo `docs/en/src/`).
- **Layout:** single exploration pane with configurable
  layouts/panels, selection list, filter/sort pipeline, FIFO
  preview integration, “virtual root”.
- **Size:** “fast, minimal” is the README's framing; no byte/RAM
  figure in sources read. Rust+LuaJIT binary weight unmeasured.
- **Grade for tam-file: B+ as a design reference, D as a
  dependency — the message-passing model is the best in this
  category, and it is welded to LuaJIT, which Tamlinux forbids.**
  MIT: ideas may be reimplemented; the runtime may not be adopted.

## Ideas worth taking

- **Message-passing architecture — consider (PH03/PH06).**
  xplr's core idea: keys, shell results, Lua calls and hooks all
  emit *messages* (`CallLua`, log success/failure, mode switches)
  that one state machine applies. Tam-file's C equivalent is an
  internal action/message queue feeding the PH03 worker/task
  model: every completion (scan batch, copy progress, preview
  ready) is a message with a stale-job discard rule, so a slow
  preview that finishes after the cursor moved is dropped, not
  painted. This is the cleanest statement of tam-file's own
  non-blocking requirement (PH01 decision) — adopt the shape,
  in C, with no scripting layer behind it.
- **Filter/sort as an explicit pipeline — adopt (PH02).**
  xplr treats searching, filtering and sorting as a composable
  pipeline over the entry list, with the current expression
  visible. Tam-file PH02 (sorting/filtering 0.2.1, incremental
  find 0.2.2) should adopt the same contract: one pipeline state,
  always displayed in the status row, selection scoped to its
  visible output. Pipeline-as-data also makes “select all”
  semantics auditable.
- **Customisable layouts as data — consider (PH01/PH05).**
  Layouts/panels defined in config (which panes, which ratios)
  rather than compiled in. Tam-file's INI config (`tam-file.ini`,
  `theme.ini`, PH01) can carry a small layout section: Miller
  columns default, single-list narrow mode, preview toggle.
  Accessible-via-INI is the limit — no layout *language*.
- **FIFO preview seam — consider (PH04).** xplr and nnn both use
  a FIFO to stream “hovered entry” paths to an external
  previewer. Tam-file PH04 preview via `tam_exec` can adopt the
  same *contract* (path out, preview in, cancellation by
  supersession) without adopting xplr's implementation: external,
  timeout-bounded, text fallback always available on VT.
- **External `-m` messages / CLI orchestration — consider
  (PH06 seam).** xplr can be driven by shell messages, making it
  an orchestrator for other CLI tools rather than a shell
  replacement. Tam-file's PH06 handoff contracts (`tam-edit`,
  `tam-grid`, `tam-clif`) are the local form: documented
  command/flag contracts between Tamlinux programs, no daemon,
  no socket protocol required at PH01–PH05 depth.

## Things to avoid

- **Embedded LuaJIT — reject, on Tamlinux's Lua rule.** xplr's
  Lua is LuaJIT (Lua 5.1 semantics) via `mlua`/`vendored-lua`.
  Tamlinux's standing rule is Lua 5.5, written 5.4-compatible;
  a Lua 5.1/JIT dialect conflicts directly and would fork every
  user script Fred writes. Tam-file in any case has *no* Lua
  runtime by PH06 decision (0.6.1: “no Lua runtime”); scripts
  live in standalone tools, and tam-file config stays INI. Any
  xplr Lua example (`xplr.fn.custom.*`, `CallLua` messages) is
  design reference only — reimplement the message, not the Lua.
- **Rust core — reject.** Pure C17 + libtam only (PH01).
- **Modal modes as defaults — reject.** Tam-file has one shared
  `tam-idol` map; modes only as user `keymap.ini` in PH05 (0.5.3).
- **Plugin/package-manager ecosystem — reject.** No plugin
  runtime in tam-file; integrations are external commands.
- **Maintenance-mode upstream as a dependency — reject.** No v2
  planned; check design against frozen v1.x behaviour only.

## Where to look

- README (orchestrator framing): `raw.githubusercontent.com/sayanarijit/xplr/main/README.md`
- Book sources (Concept, Lua Function Calls, modes/messages):
  `raw.githubusercontent.com/sayanarijit/xplr/main/docs/en/src/lua-function-calls.md`
  and siblings under `docs/en/src/`
- `Cargo.toml` (`mlua` luajit feature, `vendored-lua`):
  `raw.githubusercontent.com/sayanarijit/xplr/main/Cargo.toml`
- <https://github.com/sayanarijit/xplr>, <https://xplr.dev/en>

## Evidence

- **docs-read**, 2026-12-19: README, book Lua-calls page,
  `Cargo.toml` LuaJIT dep, xplr.dev contents. Status via API.
- Gaps: no source read/build/run; layout/FIFO detail partly
  survey-corroborated. “Fast/minimal” unbenchmarked.

# Ideas from FileView (fv)

## What it is

- **Maintainer:** Hiro-Chiba (handle; no fuller name established here).
- **Language:** Rust core; Lua plugins (per CSV; plugin surface not opened
  this run).
- **Licence:** MIT (badge in primary README; `LICENSE` file not opened).
- **Status/version:** Active and young — CSV: created 2026-01-20, 33
  releases, 18 stars at check; README cites a 3.0 release (2026-10-05).
  Star/release counts are CSV-only, unverified this run.
- **Repo:** https://github.com/Hiro-Chiba/fileview
- **Model:** Tree browser with preview, whose centre is one unified
  `Ctrl+P` query: filename fuzzy search, content search, and a small
  filter DSL (`ext:rs git:changed`, `text:TODO`) respecting `.gitignore`.
  The same queries run as a CLI with JSON output; an MCP server and
  Claude Code integration are claimed in linked docs.
- **Size:** Small community, no binary size verified — treat as unproven.

## Ideas worth taking

- **One query grammar for UI, CLI and scripts — adopt (PH04).** This is
  the best search idea in the category: the words typed in `Ctrl+P` are
  the words typed on the command line, and `--json` makes results
  consumable by tam-clam and by agents. Tam-file should define the small
  DSL once (extension, git-changed, literal text, glob), use it in the
  UI search (PH04) and in any script face, and keep content search
  delegated to `rg` exactly as FileView itself requires `rg` on PATH.
- **Filter DSL tokens `ext:` / `text:` / `git:` — adopt the tokens.**
  They are short, composable, explainable in one help line, and degrade
  gracefully: filename terms work without `rg`, content terms say so
  when `rg` is absent (PH04 fallback rule). Put the grammar in help and
  in the shared keymap docs, not in a modal language.
- **Width-aware preview degradation — adopt (PH04).** Markdown renders
  only when the preview pane is at least 80 columns wide, raw source
  otherwise. Tam-file's version: choose preview richness by actual pane
  width and `TERM` (24-row `TERM=linux` gets raw/paged text), never by
  a setting the user must remember to fix on a VT.
- **Git diff/staging in preview — consider (PH06).** Seeing staged vs
  unstaged state where the file sits is the right Tamlinux-dev context.
  Keep it read-only and delegated (`git` via `tam_exec`, PH06 divergence
  hooks); staging *from* the file manager needs the PH03 safety story
  first and is not adopted here.
- **Lua plugins — consider (future seam).** A Lua plugin surface aligns
  with Tamlinux's Lua 5.5-written-5.4-compatible rule, unlike LuaJIT
  embeddings. But tam-file's decided seam is INI config plus delegated
  external tools (PH04); a plugin API is a later, separate decision.
  Note FileView as evidence the seam is viable, not as a reason to rush.
- **Enter on a content hit opens the exact line/column — adopt (PH04).**
  Search results must land the cursor on the hit, not just the file;
  synthesis.md's results-view trial already assumes this. Cheap once
  `rg --json`-style matches are parsed in the worker (PH03/PH04).

## Things to avoid

- **Do not adopt an MCP server by default.** It is an interface decision
  with an agent-facing attack/format surface; the CLI+JSON face delivers
  most of the scriptability with none of the protocol commitment. Revisit
  only if a Tamlinux agent workflow actually needs it (PH06).
- **Do not build the search engine.** FileView delegates content search
  to `rg`; tam-file delegates to `fd`/`rg`/`fzf`/`zoxide` (PH04). The
  DSL is ours, the walking is theirs.
- **Do not import the Rust stack, mouse-first navigation, or image/video
  preview breadth** on a `TERM=linux` promise. Keyboard-first, shared
  keymap, text fallback first (PH01/PH04).
- **Do not trust the breadth claims.** MCP, Lua plugins and preview kinds
  are README/linked-doc claims from a months-old project; nothing here
  was run.

## Where to look

- [FileView README](https://github.com/Hiro-Chiba/fileview) — `Ctrl+P`
  DSL, CLI/JSON queries, 80-column Markdown rule; primary, read this run.
- Linked docs (`docs/`, `CHANGELOG.md`) — verify MCP/Lua claims there
  before quoting them; not opened this run.
- [synthesis.md](../synthesis.md) results-view trial (PH04) for the
  bounded, labelled, cancellable results contract.

## Evidence

- **Grade: README-only** (primary `README.md@main` read 2026-12-19; no
  source, no linked docs, nothing run).
- CSV-verified-but-not-rechecked: MIT licence (badge seen, file not
  opened), release count, star count, Lua-plugin details.
- Gaps: whether the DSL composes (`text:` cannot combine with filename
  filters, per README), JSON schema stability, and MCP behaviour are
  all unverified. Young project — re-read before acting.

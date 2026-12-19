# Ideas from nav (Jojo4GH)

## What it is

- **Maintainer:** Jojo4GH (Jonas Broeckmann per GitHub profile snippet
  seen via search this run — secondary, not confirmed in the README).
- **Language:** Kotlin/Native (Kotlin Multiplatform; JVM/MinGW targets
  also listed in the README badges).
- **Licence:** MIT — licence badge in the primary README links
  `LICENSE.md`; that file was not opened this run. CSV said “unverified”;
  search corroborates MIT (AUR/Nixpkgs/Debian RFP), flagged secondary.
- **Status/version:** Active enough to have a v1.5.2 tag whose README was
  read this run; exact release date not verified here.
- **Repo:** https://github.com/Jojo4GH/nav (default branch `master`;
  `main` raw README 404s, `v1.5.2` tag README fetched successfully).
- **Model:** Interactive `ls`+`cd` replacement: arrow navigation,
  type-to-filter with Tab autocomplete, edit a file on the fly, Enter
  moves the parent shell to the current directory. A macro system
  (marked experimental in the README) runs conditions/actions over
  entries; files/dirs can be created and commands run in place.
- **Size:** No size claimed; Kotlin/Native runtime weight on old
  hardware is unmeasured and, for tam-file, moot (see reject below).

## Ideas worth taking

- **Type-to-filter with Tab autocomplete — consider (PH02/PH04).**
  Typing filters the listing and Tab completes the token under the
  cursor; this is the everyday core of navigation-first tools and
  matches tam-file's built Ctrl+P type-ahead (0.2.2) and `/` find.
  The transferable refinement is completion *inside* the filter:
  complete path fragments as the user types, without leaving the
  keymap. Keep it in the shared keymap — one binding, documented once.
- **Enter moves the shell to cwd — adopt (PH02).** The `cd`-on-exit
  contract, again: subprocess prints/writes the directory, the shell
  function owns the actual `cd`. Tam-file already carries this as
  `--cwd-file` (PH02/PH05); nav is one more independent confirmation
  that the seam, not a socket/protocol, is the right shape.
- **Edit-on-the-fly without leaving the navigator — consider (PH02).**
  Opening `$EDITOR` on the focused file and returning to the same
  listing/scroll position is cheap and expected. Tam-file's opener
  rules go through `tam_exec` (PH02); the lesson is state preservation
  across the editor round-trip, not a built-in editor.
- **Macros as user-defined condition→action rules — consider, late.**
  A small, INI-expressible equivalent (match name/extension, offer a
  command) could serve power users without a plugin runtime. But nav's
  macro language is a DSL to design, document and test; defer until
  PH04 external-command plugins show what users actually bind. Ideas
  only — no commitment to nav's condition/action vocabulary.

## Things to avoid

- **Do not adopt Kotlin/Native (or JVM) anything.** Pure C17 + `libtam`
  only; no toolchain Fred must keep alive for one navigator.
- **Do not copy the macro DSL wholesale.** An experimental, undocumented-
  in-full scripting language is a maintenance surface tam-file has not
  budgeted; PH04's manifest+executables plugin seam is the decided path.
- **Do not add “stylish” decoration as a feature.** Icons/colour styling
  systems assume modern terminals; on `TERM=linux` 24-row they must all
  collapse to plain text, which demotes them from features to options.
- **Run-commands-anywhere without the PH03 task model — reject.**
  Arbitrary commands from the listing need the worker/cancellation/
  review treatment (PH03), never a direct `system()` on Enter.

## Where to look

- [nav README (v1.5.2 tag)](https://github.com/Jojo4GH/nav) — features,
  installation (AUR `nav-cli`, scoop), macro section; primary, read
  this run. Note the README itself calls macros experimental.
- `LICENSE.md` in the repo — open before quoting MIT as primary-verified.
- [synthesis.md](../synthesis.md) shell-seam section for the `--cwd-file`
  contract this reinforces (PH02/PH05).

## Evidence

- **Grade: README-only** (primary `README.md@v1.5.2` read 2026-12-19;
  no source read, nothing run, no macro attempted).
- CSV gaps corrected/flagged: licence was “Unverified” in the CSV —
  MIT is now badge-plus-secondary corroboration, still not licence-file
  verified; maintainer full name is handle-plus-search-snippet only.
- Unverified: release cadence after v1.5.2, binary weight, behaviour on
  `TERM=linux`, and macro semantics beyond the README's outline.

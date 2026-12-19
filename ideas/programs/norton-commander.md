# Ideas from Norton Commander

## What it is

The prototypical orthodox file manager by John Socha (Peter Norton
Computing), written in C and x86 assembly, released for MS-DOS in 1986
and discontinued after DOS 5.51 in 1998. Two panels act as
source/destination, Tab switches between them, F5 copies and F6 moves,
a function-key bar carries Ctrl/Alt layers, a viewer/editor is built
in, and a command line is always present. Wikipedia (quoting Socha)
gives a 1984 start and 1986 release.

- Era: MS-DOS, 1986–1998.
- Maintainer/vendor: John Socha, Peter Norton Computing.
- Language/platform: C and x86 assembly; MS-DOS.
- Licence: proprietary.
- Status: discontinued (last DOS version 5.51, 1998).
- Repository: none.

## Ideas worth taking

- **Source/destination on screen — adopt.** The grammar every clone
  inherits: left panel is where files come from, right panel is where
  they go, Tab switches, and the destination is visible before the
  user commits. tam-file should keep this literal: a paste names its
  target folder in the header, and the user can inspect the source
  again without changing the destination. No other metaphor has
  survived forty years of clones this intact.
- **Visible function-key bar — adopt.** The bottom F-key strip with
  context labels is discoverability for a keyboard-only user: the
  available verbs are on screen, not memorised. On a 24-row
  `TERM=linux` screen this must degrade gracefully — compress to the
  active context's keys, show counts when marks exist, and share the
  keymap so the bar and the manual can never disagree.
- **Command line always present — consider.** Norton's always-there
  command line made running a program from the panel zero-distance.
  tam-file can take the cheap version: a temporary prompt row on
  demand, returning its row afterwards, since a permanent row costs
  two of 24 rows forever.

## Things to avoid

- **DOS runtime and proprietary code — reject.** There is no source to
  reuse and no DOS to run on. The interface grammar transfers; nothing
  else does.
- **Function-key dependence without fallback — reject.** Many terminals
  and VTs mangle or swallow F-keys. Every F-key verb needs a
  letter-key equivalent in the shared keymap, or the program fails
  exactly where Tamlinux must work.

## Where to look

- Wikipedia, "Norton Commander", quoting Socha on C + assembly and
  the 1984 start (secondary, flagged in the CSV).
- Any living orthodox manager (mc, far2l) for the grammar in use.

## Evidence

Secondary, dated 2026-12-19. Source: historical row of
`ideas/linux-file-managers-2026-12-19.csv`. Gaps: no primary repository
exists; dates rest on Wikipedia's account; no code was read.

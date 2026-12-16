# File browser survey, 2026-12-16

How can a user collect files, check the scope of a command and return
to a search on a 24-row console? Baseline [0.2.2](../ROADMAP.md),
especially [selection](../plans/P03-async-file-ops.md) and
[search](../plans/P04-previews-and-search.md). [Yazi](../ideas/yazi.md)
and [Folio](../ideas/folio.md) are the existing comparisons.

Read the local MC source and man page. Searched for MC forks and keybar
issues, nnn selection across directories, Vifm local filters and history,
and Dolphin split view and selection mode. Stopped after covering direct
actions, compact contexts, filtered lists and a graphical alternative.
This was a documentation pass outside MC. No runtime measurements,
exhaustive issue review or fork audit. Web manuals can change.

| Evidence and license | Recommendation and cost | Check |
| --- | --- | --- |
| [MC 1cc1022](../ideas/mc.md), GPL-3.0-or-later | Proposed design adaptation. Reuse one status row. Defer panelized results until search can bound memory and cancel workers. | Remap an action, then revisit a hit after renaming it. |
| [Dolphin KF6](../ideas/dolphin.md), GPL-2.0-or-later entry point | Proposed design adaptation. Derive actions from marks to avoid maintaining another mode. Defer split view. | Clear the last mark and resize during selection. |
| [nnn Concepts, April 2026 revision](../ideas/nnn.md), BSD-2-Clause | Proposed inspiration for review across folders. Keep paths in memory only. Defer multiple contexts. | Open two instances and check their copy sets stay independent. |
| [Vifm 0.14 series](../ideas/vifm.md), GPL-2.0 project listing | Proposed inspiration for filtered counts. Count from the existing view without rescanning. | Find a hidden name, then clear the filter. |

[MC's fork list](https://midnight-commander.org/other/) identifies
mc^2 as based on 4.8.17 (2016). Reject its Lua direction and the
Windows port mcwin32 for this Linux C17 project. No extra libraries,
persistent path logs or background indexing needed for these proposals.
No code or assets copied. Credit the linked designs and verify exact
file licenses and notices before any reuse.

Start with the [selection trial](../ideas/synthesis.md). Keep the
existing status row unchanged if users already predict the affected
files reliably. All recommendations await a decision.

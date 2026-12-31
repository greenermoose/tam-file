# Design a Workshop and hand it off

A proposed convention for Tamlinux repositories, piloted in tam-file.
The test of a good handoff is whether a new agent can start with the
checkout alone, launch the comparison and describe the next change and
the decision that still belongs to Fred.

## Where to look

| Location | What belongs there |
|---|---|
| work/WHATNOW | One current pointer per active trial, its state and next action |
| plans/Pnn-subject.md | The question, designs, shared tasks, acceptance, gaps and decisions |
| playpen/workshop/ | Optional runnable Workshop lab, local build, shared samples and checks |
| playpen/workshop/subject/ | Workshop manifest and one subfolder per design, including Today |
| work/Wn-subject | Session history, what worked and what failed |
| src/ and tests/ | Accepted product behavior and regressions once requested |

Use the Workshop subject ID for the catalog folder, such as `files`.
With several subjects, keep subject-specific code beside its manifest
and share only genuinely common helpers. Keep standalone demos directly
under playpen. A text-only proposal can stay in plans until it runs.
A component that already ships Workshop designs should keep its installed
catalog in the owning source tree and link to it from the plan.

This keeps executable trials discoverable without adding a top-level
folder to every repository. A general design/ folder would overlap plans,
ideas and architecture. Reserve an independent workshops/ tree for a
repository whose product is a catalog of workshops.

## Working together

1. **Frame the question.** Fred names the task and constraints. Codex or
   Claude writes the supporting plan. A second agent can critique it against
   the same user tasks. Agree who edits the plan. Mark suggestions as open.
2. **Build the first pass.** Use Today's behavior as the control. Compare
   two or three alternatives using the same data and starting point. Keep
   the production build independent. Include a short launch command, safe
   reset, keys and a repeatable check. Keep generated files out of Git.
3. **Hand over a tested revision.** The outgoing agent updates the plan and
   WHATNOW, commits the trial with its session record and releases its
   claims. Give Fred the branch and commit in the handoff. A new agent
   checks its checkout and claims its edits. For simultaneous work, assign
   disjoint designs and one editor for shared files. No transcript needed.
4. **Finish the trial.** The receiving agent runs the checks before editing,
   reproduces the first gap, finishes the agreed tasks and records evidence
   and limits. If a prerequisite is missing, say which check is unverified.
   Do not infer approval from a working prototype.
5. **Choose and close.** Fred tries the alternatives. Record the dated
   choice, including mixtures and rejections. If integration is requested,
   give it a product milestone and tests. Link it from the plan. Once the
   comparison is no longer needed, retire registration before removing the
   trial. Retain the plan and Git history. Leave a useful demo if desired.

## Copyable handoff

> Continue tam-file P07 on dev. Read work/WHATNOW and
> plans/P07-file-viewer.md. Run make -C playpen/workshop check, reproduce
> the first unfinished task, then finish the comparison in the playpen.
> Keep Today and the shared samples comparable. Record checks and gaps.
> Stop for Fred to choose. Leave the installed file manager alone.

For another subject replace the repo, plan, branch, command and stopping
point. Include the commit if moving between checkouts. A handoff is ready
when the plan states what runs, what is simulated, what failed, the next
testable task, the checks and the decision owner.

## Proposed additions to tam-idol

- Document the optional directory in arch/layout.md and the playpen
  template. Add a short supporting-plan example in plans and one example
  pointer in work/WHATNOW guidance. Keep one live task list in the plan.
- Provide a tiny example with a baseline, a variant, shared fixtures and a
  local Makefile with check, run and clean targets. Use the existing
  Workshop manifest format and validators. Avoid a second schema.
- Only when a trial exists, have idol-check check the plan link, local
  instructions, manifest paths and absence of tracked binaries. Keep
  graphical execution opt-in. A repository without a trial still passes.
- Pilot in a second component before changing the standard. Review the
  pilot with Fred, version tam-idol if adopted, then let repositories pick
  up the templates through ordinary standards updates.

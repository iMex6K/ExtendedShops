# Fixing a bug at its cause

How a bug is fixed here since 2026-12-26: where it comes from, not where it shows. `CLAUDE.md` has the short form.
How to find the cause fast: [bug-finding.md](bug-finding.md).
Each rule says why it exists and how to check it. "The pull request says" means its section "Cause".

## Before the fix
1. **No fix without a proven cause.** Otherwise only the symptom goes and the bug comes back elsewhere.
   Check: the pull request says "Cause: ... Proof: ..." (a log line, a test or a place in the code).
2. **Reproduce first, then change.** What cannot be triggered cannot be shown as fixed.
   Check: the steps are in the pull request. If it cannot be reproduced, the first change adds only the log line that
   will show it, no fix on suspicion.
3. **Walk back to the first wrong state.** Where a bug is seen is rarely where it starts.
   Check: the pull request names who writes the wrong value first: the game, this mod or another mod.
4. **Compare with a case that works** (another item, the other lead, the last good version, the game without the
   mod). The difference is the shortest way to the cause. Check: the comparison is named.
5. **One guess at a time, with the expected result written down before the test.** Otherwise nobody knows what
   helped. Check: in a bundled build every fix is its own commit and can be told apart in the log.

## The fix
6. **Fix it where the wrong state is made.** Repairing it afterwards leaves a gap the player sees as a flicker or a
   missing piece. Check: "put on again", "once more", "after X seconds" or "in case it still" in a fix means back to
   rule 3.
7. **No timer, retry or wait as a solution.** They hide a wrong order. Check: a new wait names the event it waits for
   and why that event cannot be hooked. A search spread over ticks to save time is no such wait.
8. **No special case for a single item.** An exception for one hash repairs one case and leaves the others broken.
   Check: a new fixed hash in the code comes with the proof that only this item differs. Tables made by `tools/` and
   the game's own identifiers are not meant.
9. **Make the wrong state impossible.** One fact has one source, instead of two lists brought into line afterwards.
   Check: the pull request says in one sentence what is always true now; a test holds it where one can.
10. **Catching a fault must not hide it.** A silent "if empty, return" makes the next bug invisible.
    Check: what should never happen writes a warning with its code from `game/log_codes.hpp`.
11. **A workaround is the exception and is called one.** Some causes lie in the game, the loader or another mod.
    Check: the code says why it is there and when it can go; the pull request says "Workaround: yes" and the open
    points get an entry.

## After the fix
12. **Show that this fix is what helped.** Bugs also vanish by chance. Check: the steps of rule 2 fail before and pass
    after. Otherwise the pull request says "not tried in the game".
13. **Every fix gets a test that fails without it.** Check: a test in `tests/`; for what only the game can show, a step
    in the self-test.
14. **Look for the same cause everywhere and remove what the fix makes useless.** One mistake is often made in several
    places, and old workarounds make new bugs. Check: the pull request names the places searched and what was deleted.
15. **After two failed fixes no third one.** Then the design is usually wrong. Check: the attempts are taken back and
    the maintainer gets a short analysis with a proposal.

## Read more
Ideas only, no text or code taken over: Zeller, *Why Programs Fail*
([Fixing the Defect](https://www.st.cs.uni-saarland.de/whyprogramsfail/pdf/FixingTheDefect.pdf)); Agans, *Debugging*
([summary](https://dwheeler.com/essays/debugging-agans.html));
[Systematic Debugging](https://skills.sh/obra/superpowers/systematic-debugging);
[Effective Troubleshooting](https://sre.google/sre-book/effective-troubleshooting/);
[How SQLite Is Tested](https://www.sqlite.org/testing.html);
[Data Invariants](https://buttondown.com/hillelwayne/archive/data-invariants).

# Finding a bug fast

How the cause of a bug is searched here since 2026-12-26. This page ends where the cause is proven; then
[bug-fixing.md](bug-fixing.md) takes over. `CLAUDE.md` has the short form. A test build and a round in the game are the
most expensive step, so everything a log, the code or an existing build can answer comes first.

## First, without a build
1. **Write the bug down in one sentence:** what happens, what should happen, where, with which character, how often,
   and since which version. A gap in it is the first thing to look up, in the logs before asking anyone.
2. **Check the basics.** Many searches run in the wrong place. The header of `ExtendedShops.log` names version, runner,
   VISE, game build and settings; `logs\install_check.txt` the other mods and clashes; `logs\reload.log` a hot reload
   before the bug. Without `debug_log=1` or `developer=1` a missing line proves nothing.
3. **Look for what is known already:** `docs/notes/`, [log-codes.md](notes/log-codes.md), open and closed issues, and
   `git log -S"<name>" origin/dev` for when a piece of code came or went.
4. **Read the log before the code, and the first odd line before the last.** Start with `tools/logsum.py`, then read
   the part's own log from the last good moment to the bug. Later errors are often only results of the first.
5. **Lay a good and a bad run side by side.** Same steps, times taken out, then the first line that differs. For
   recorder scenes: `python3 tools/logq.py --dir <...> diff "scene 1" "scene 2"`.

## Narrow it down
6. **Cut the search in half each time.** Pick the check that rules out the most, not the most likely detail. These cuts
   need no new build: `enabled=0`, the switch of the one feature, half of the other mods, the other character, a fresh
   start instead of a hot reload.
7. **It worked before: search the versions, not the code.** First read the changes between the last good and the first
   bad version. If that is not enough, halve between builds that exist already (10 versions need at most 4 tries).
   `git bisect run` only where a test in `tests/` shows the bug; exit code 125 skips a commit that does not build.
8. **Shorten the steps until every one is needed.** Leave out one at a time; if the bug stays, it was not needed. What
   remains often names the cause and becomes the test.
9. **Write down two or three guesses and run the check that tells them apart.** For each: "if this is it, the log
   shows ...". A check that comes out the same for every guess is not worth a round.

## Measure
10. **Use the tools that are there before writing a new one** (table below).
11. **New log lines go to the borders between the parts** (the game calls the hook, the hook decides, the mod calls the
    game, the result on the ped), with the values, who called and which path was taken. One build carries the lines for
    all open guesses and all open bugs. Research lines are Debug (`dev:`) and go when the question is answered.
12. **A crash address is where it ended, not where it began.** Order: the `CORE-E02` line (module and offset),
    `last_call=`, warnings and `HANG WATCH` lines before it, gaps in the times (a gap of about 30 s: the game stood
    still and its own watchdog may have ended it). Then compare several crashes: only what all of them share counts.
13. **For a bug that comes and goes, find what differs, not a longer wait.** Suspects in this order: state left from
    before (hot reload, save, other character), the order of events, files still loading, another thread. Log order,
    thread and caller in short lines, because much logging shifts the timing. Know how often it happens: with 1 in 5,
    three good runs prove nothing, 14 do (95 %).

## Keep moving
14. **Note every try in the issue or pull request:** guess, expected, seen, ruled out. Nobody tests the same thing twice,
    and the next one can go on from there.
15. **Two guesses refuted, or half an hour without a new fact: stop and start over from the facts.** Explain the way
    from the player's press to the bug step by step, with the proof for each step; the first step without proof is the
    next check. Is the changed code running at all? Questions to the maintainer: only what no log can answer, all at
    once.

**Found** means: the first wrong state and who writes it are known, and you can say beforehand when the bug comes and
when it does not.

## Which tool for what

| Bug | Look here first |
|---|---|
| Any | `python3 tools/logsum.py --dir <plugins\ExtendedShops>` (`--previous`, `--code STYL-W21`, `--file logs\styles.log`), `logs\summary.txt` |
| Crash | `CORE-E02` and `last_call=` ([logging.md](logging.md#the-last-game-call)); after a restart `CORE-W03` and `logs\summary.previous.txt` |
| Crash in `ExtendedShops.asi+0x...` | the function's name, below |
| Game hangs | `HANG WATCH` and `CORE-W04`: they name the step |
| Stutter | the hook times in the log (`developer=1`, `src/dev/hook_times.hpp`) |
| A bought style is gone | the `cause=` line in `logs\styles.log` ([look-loss-log.md](notes/look-loss-log.md)) |
| Shop, tile, price, purchase | the recorder with a scene (<kbd>Ctrl</kbd>+<kbd>F9</kbd>) and `tools/logq.py` ([recorder.md](notes/recorder.md)) |
| A saved game does not load | `logs\start.log` ([start-watch.md](start-watch.md)) |
| Together with another mod | `logs\install_check.txt`, `CORE-W01`, `tools/check_other_mods.py` |
| Fitted styles | `logs\convert.log`, `logs\fit.log`; run `esconvert` on its own, without the game |

**From an offset to a function.** The shipped file has no names in it. Check out the commit of the crashed version,
build it with names (`STRIP=true ./build.sh clean`; the code is the same) and look the address up. It only fits with the
same compiler version as the crashed build. The name is the last function that starts at or before the address:

```
base=0x$(x86_64-w64-mingw32-objdump -p build/ExtendedShops.asi | awk '/^ImageBase/{print $2}')
x86_64-w64-mingw32-nm -C -n build/ExtendedShops.asi |
    awk -v at="$(printf '%016x' $((base + 0x40000)))" '($1 "") <= (at "") && $2 ~ /[tT]/ {line = $0} END {print line}'
```

## Read more
Ideas only, no text or code taken over: Agans, *Debugging* ([summary](https://rugvedmhatre.github.io/book-notes/debugging-book));
Zeller, [Scientific Debugging](https://courses.cs.duke.edu/compsci308/spring26/readings/Zeller_Scientific_Debugging.pdf)
and [Delta debugging](https://en.wikipedia.org/wiki/Delta_debugging);
[Fighting regressions with git bisect](https://www.kernel.org/pub/software/scm/git/docs/git-bisect-lk2009.html);
[Crash Dump Analysis](https://learn.microsoft.com/en-us/windows/win32/dxtecharts/crash-dump-analysis);
[Systematic debugging](https://raw.githubusercontent.com/Ludenox-GIT/portable-agent-skills/main/skills/systematic-debugging/SKILL.md);
[Video game debugging bottlenecks](https://arxiv.org/html/2510.08834v1).

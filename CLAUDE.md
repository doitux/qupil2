# Qupil 2 – Start for Claude

Read these before any change; they are binding (German, in this repository):

1. `.qupil-wissen/themen/qupil2-entwicklungsleitlinien.md` – safety limits S1–S5, how every change is
   made (§4.6), review reports (§4.7), release limits (§5.3)
2. `.qupil-wissen/themen/qupil2-roadmap-aufgaben.md` – the current plan
3. `.qupil-wissen/themen/qupil2-offene-punkte.md` – points deferred to a phase: read all points of the
   phase before starting it; its report names each by number
4. `.qupil-wissen/projekt-entscheidungen.md` – the user's decisions; never delete one, contradictions go
   to the user as scenarios with variants

Hard rules, short:
- Only invented data in tests, pictures and documents; no tokens, passwords or coupling links anywhere.
- Data paths test-first: the failing test in its own commit before the code, then a sabotage check that
  stays in the repository (`tools/dev/sabotage.py` with a case list; its result goes into the report).
- Real data stay on schema 8 until phase 6; nothing changes real notes or real Nextcloud data.
- Merge to `main` only with the user's approval and after a review round without blockers.
- Review reports invite the whole new code in depth and hold "## Abgleich mit den Leitlinien".
- A promise to do something later names what makes sure of it (rule check, test, list), or says there
  is nothing.
- Before "done": `tools/dev/check-all.sh` (it runs `python3 -I tools/dev/check-rules.py --base origin/main`,
  the checker's counter-tests, build, tests and UI cases); then wait for CI on the last commit.
- A point done or postponed goes into its phase report as `- OP-NN | Stand: … | Nachweis/Grund: …`; the
  report's "## Abgleich mit den Leitlinien" has one row per key listed in the guidelines, with evidence.

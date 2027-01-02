# Agent Notes

## Project Overview

rinform-glulx is a Russian language library for the Inform 6 interactive fiction compiler, targeting the Glulx virtual machine.

## Build & Test Environment

### Required tools

- **Inform 6 compiler** (`inform`) — compiles `.inf` source to `.ulx` Glulx game files
- **Glulxe interpreter** — runs `.ulx` files. Tests need the **cheapglk** (dumb terminal) build, installed as `dglulxe`. The curses/ncurses build (e.g. brew's default `glulxe`) does NOT work for automated testing.
- **Python 3** — runs `regtest.py` test harness

### Installing dglulxe from source

The cheapglk build of glulxe is not typically available as a package. To build it:

1. `brew install cheapglk` (or build from https://github.com/erkyrath/cheapglk)
2. Clone https://github.com/erkyrath/glulxe
3. Build with: `make CC=gcc CFLAGS="-g -Wall -Wmissing-prototypes -Wno-unused -DOS_UNIX -I<cheapglk-include-dir>" GLKINCLUDEDIR=<cheapglk-include-dir> GLKLIBDIR=<cheapglk-lib-dir> GLKMAKEFILE=Make.cheapglk`
4. Copy the resulting `glulxe` binary to PATH as `dglulxe`

Requires `build-essential` (gcc, make, libc6-dev) on Ubuntu/Debian.

### Compilation flags

Standard compilation command:

```sh
inform +../library,../libext +language_name=Russian -DG -Cu '$DICT_CHAR_SIZE=4' '$DICT_WORD_SIZE=12' -D <source.inf>
```

**Important:** `$DICT_WORD_SIZE=12` is required with Inform 6.44+. Without it, Russian verb entries like `перезапуск!` and `перезапуст` truncate to the same dictionary word, causing a "Two different verb definitions" compile error. Both `tests/test.sh` and `demos/demos.sh` pass this flag; keep it in any ad-hoc build command you run.

The same truncation is a trap for `name` stems: two stems that differ only past the 12th character become one dictionary word and the parser silently picks the first. Keep distinguishing stems within 12 characters.

### Compiler warnings

The suite currently compiles with **zero** warnings (`tests/test.out` after `./test.sh` contains no `Warning` lines). Treat a new warning as a regression, not as noise.

## Test Suite (post PR #44 merge)

Tests use Andrew Plotkin's `regtest.py` framework. Located in `tests/`.

### Test files

| Source | Test | What it covers |
|---|---|---|
| `_Sources/test.inf` | `_Tests/test.test` | Core verbs: inventory, look, take/drop, put in/on, open/close/lock, enter/exit, NPC interaction, sensory verbs, misc actions, profanity, score/undo |
| `_Sources/walking.inf` | `_Tests/walking.test` | All 14 directions × 10 movement verbs, abbreviations, hyphenated/non-hyphenated forms |
| `_Sources/basic_meta_verbs.inf` | `_Tests/basic_meta_verbs.test` | `тест`/`тест2` meta verbs. Quit/restart marked TODO (hard to test with regtest) |
| `_Sources/ambiguity.inf` | `_Tests/ambiguity.test` | Pronoun resolution, disambiguation, NPC commands, gender variants |
| `_Sources/declension.inf` | `_Tests/declension.test` | Plural accusative for animate (m/f/n) and non-animate (m/f/n) objects |
| `_Sources/inflection.inf` | `_Tests/inflection.test` | RusMCE paradigms via `мета! форм` (`*` blocks, one per object): each `SM_Req`/`SF_Req`/`SN_Req`/`PL_Req` nreq row (incl. adj. 64–66), `!` slots (`синий шар`, `недели`, `Онегин/!`), animate vs `anim_grammar` (`красзвер`, `оловсолд`), `prch` branches |
| `_Sources/take_errors.inf` | `_Tests/take_errors.test` | Take failure messages (LanguageLM ##Take n=4–13): lab room for n=4–12; separate sack room for n=13 (SACK_OBJECT) |
| `_Sources/parser_declension.inf` | `_Tests/parser_declension.test` | Parser `LanguageRefers` via game verbs: `осмотреть`/`изучить`/`дотронуться` (cAcc), `вынуть` (cAcc+cGen), `взять`/`бросить` (cAcc), `дать`/`показать`/`бросить в` (cDat), `спросить у`/`просить у` (cGen), `запереть`/`отпереть` (cIns+key), `войти`/`выйти` (cAcc+cGen), `внутри`/`в` сейфа (cGen/cAcc), `под` (cIns), `прислушаться к` (cDat); mirrors key `inflection.inf` objects and compound/`!!`/`anim_grammar` cases. |
| `_Sources/scoring.inf` | `_Tests/scoring.test` | Score, FullScore, NotifyOn/Off, turn/score strings |
| `_Sources/system.inf` | `_Tests/system.test` | Version, Save, Restore |
| `_Sources/pronouns_parser.inf` | `_Tests/pronouns_parser.test` | Parser input: *ему*/*ей*/*их* with Give/Show/ThrowAt/Take |
| `_Sources/numerals.inf` | `_Tests/numerals.test` | `PScore`/`PTurns`/`NEnd`, `LanguageNumbers` via `мета! трасс N`, negative numeral+noun Take |
| `_Sources/session_meta.inf` | `_Tests/session_meta.test` | ScriptOn/Off, CommandsOn/Off, partial CommandsRead |
| `_Sources/meta_debug.inf` | `_Tests/meta_debug.test` | DEBUG `мета!` except `форм` (see `inflection.test`) |
| `_Sources/smart_cantgo.inf` | `_Tests/smart_cantgo.test` | `libext/SmartCantGo.h` |
| `_Sources/help_routines.inf` | `_Tests/help_routines.test` | `libext/HelpRoutines.h` (`BasicBrief`) |

### Running tests

Prefer `cd tests && ./test.sh` (sixteen suites). Individual example:

```sh
cd tests
# PYTHONDONTWRITEBYTECODE stops Python caching errcheck.py as a __pycache__
# entry next to regtest.py; --checkclass=errcheck.py is the runtime-error gate
# described under "Known test issues" — without it a broken engine can still
# pass.
export PYTHONDONTWRITEBYTECODE=1
python3 ./regtest.py _Tests/test.test --vital --checkclass=errcheck.py
python3 ./regtest.py _Tests/walking.test --vital --checkclass=errcheck.py
python3 ./regtest.py _Tests/basic_meta_verbs.test --vital --checkclass=errcheck.py
python3 ./regtest.py _Tests/ambiguity.test --vital --checkclass=errcheck.py
```

### Known test issues

- Quit/restart/version commands are not tested (TODO in test files).
- `meta_verbs` quit/restart remain TODO. `мета! тп в <number>` is broken (`GotoSub` wants an object, the grammar line `'тп' 'в' number` supplies a number) and is pinned as a known defect in `meta_debug.test` — see the `**` rule below. `мета! тп к <noun>` can teleport into `(VerbDepot)` and is still not covered.
- **Engine runtime errors fail the suite.** `tests/errcheck.py` is loaded by `test.sh` via regtest's own `--checkclass=FILE` hook (`regtest.py` itself stays unpatched) and fails any command whose transcript window contains `[** … **]`, `Programming error`, `Library error` or `Fatal error`. Run single suites the same way or you lose this protection: `python3 ./regtest.py _Tests/<name>.test --vital --checkclass=errcheck.py` (add `PYTHONDONTWRITEBYTECODE=1` to avoid a `__pycache__` next to `regtest.py`).
- **`regtest.py` has no `if __name__ == '__main__':` guard** — option parsing, test parsing and the run loop execute at module level. `import regtest` (or any `from regtest import …`) therefore **runs the whole suite as a side effect**, doubling runtime and printing every `* test` name twice. `errcheck.py` works around this by pulling `Check`/`LiteralCheck`/`RegExpCheck` from `sys.modules['__main__']` instead of importing. If you write another `--checkclass` module, do the same.
- A check line whose first character is not `/` is **not** a regex: regtest strips only the *leading* `/`, so `+/^foo$` (a stray `+`, e.g. from pasting a diff) and `/^foo$/` (trailing `/` kept in the pattern) both silently degrade into literal checks that can never match. Confirm the class name in the failure — `<RegExpCheck:…>` vs `<LiteralCheck:…>` tells you which one claimed the line.
- A golden may deliberately transcribe an engine error, but **only if the expected line itself contains `**`** — that is the gate's pin marker, it exempts that whole command, and the marking line must be the command's first check. `meta_debug.test` uses this for `мета! тп в 2`; when that defect is fixed, that golden must be rewritten to the real teleport output. Do not add `**` to silence the gate on an error you have not pinned down.

### Writing goldens by hand

`tests/regenerate_inflection_test.py` does **not** exist in this repository (`tests/README.md` warns that a regen script may be missing — it is). Add paradigms by hand: append the object to `_Sources/inflection.inf`, run `printf 'мета! форм <имя>\nquit\n' | dglulxe -u tests/inflection.ulx` (the `.ulx` is built into `tests/`, **not** `_Sources/`), and paste the block into `_Tests/inflection.test`.

A plain golden line is a **substring** match (`LiteralCheck`), so `Р.п.: Сапог` also matches the wrong output `Р.п.: Сапогов`. Where the exact ending is the point, use a regex line instead — `/^Р\.п.: Сапог$` (leading `/` only, no closing delimiter; a trailing `/` becomes part of the pattern and the check can never match).

## Russian Declension System

The case declension engine lives in `library/RusMCE.h`.

### Key architecture

- **Case constants are bit flags, not sequential numbers** (`RusMCE.h:70-77`): `csOff = 0`, `csNom = 1`, `csGen = 2`, `csDat = 4`, `csAcc = 8`, `csIns = 16`, `csPre = 32`. Up to (and including) the review base `1e767f3` they were `1..6`. Anything that iterates cases must step by doubling — `for (csID = csNom: csID <= csPre: csID = csID * 2)` (as `DeclineSub` in `Russian.h` does) — `++ csID` now walks into non-case values. Being bit flags is what lets `ICVowel` take a *set* of cases in one argument (`ch0CSID`, defaulting to `csNom | csAcc`) and test it with `csID & ch0CSID`. `csNom` additionally acts as the **row key**: `CCaseEnd` selects a table row by comparing the `/…/` slot against the table's `csNom` column, which is why several rows sharing a nominative need the `!` discriminator.
- **Declension tables**: `SM_Req` (singular masculine), `SF_Req` (singular feminine), `SN_Req` (singular neuter), `PL_Req` (plural) — each maps (case, declension class) → ending
- **Object category**: `objID()` determines gender/number from `male`/`female`/`neuter`/`pluralname`/`fem_grammar` attributes
- **Name format**: Object short names use `/` delimiters to mark inflectable segments, e.g. `"оловянн/ый солдатик/"` — the parts between `/` pairs are replaced with case endings
- **Nouns vs adjectives on `-ий` — resolved by spelling, not by a flag.** SM row 3 (Евгений, Василий, литий) has nominative slot `й`, so such nouns are written with the split before the `й`: `"евгени/й"`, `"лити/й"` → `евгения, евгению, евгением, евгении`. Adjectives use class **66** (nominative slot `ий`) and are written `"син/ий мяч/"` with **no** flag → `синего мяча, синему мячу, синим мячом`. Adding a flag here is an error: `син/ий!` skips class 66 and prints `Син?` in all six cases.
- **Discriminator `!`** — a `!` at the end of a `/…/` slot makes `CCaseEnd` skip that many further table rows whose **nominative** ending matches the slot (counted into `disc` by `CCaseF`). It is meaningful only where several rows of one table share a nominative ending, and it selects *which* row the name belongs to. Two legitimate uses (both measured):
  - SM rows `0, 1` share a zero nominative and differ only in the instrumental (`-ом` / `-ым`): `"Онегин/!"` declines like Пушкин → Т.п. `Онегиным`, while plain `"Онегин/"` gives the wrong `Онегином`.
  - `PL_Req` rows 8/9/10 share nominative `я//` (and the `ы//` / `а//` groups likewise). There the flag picks the genitive plural, so **choose it by the genitive plural, not by part of speech**: Г.мн. on `-ей` → no flag; on `-ев` → `!`; zero ending or `-ий` → `!!`. Examples: `листь/я!` → `листьев`, `немц/ы!` → `немцев`, `солдат/ы!!` → `солдат`, `рыб/ы!!` → `рыб`, `слов/а!` → `слов`, `образовани/я!!` → `образований`.
  - The `PL_Req` `-и` groups (nominative `и//`) behave the same way but **the flag's effect depends on gender**, because `PL_Req` is the only table that takes a gender argument. In the `г/к/х` branch: for `has male` (and for an object with no gender attribute) the general rule holds — Г.мн. zero → `!` (`сапог/и!` → `Сапог`, `бродяг/и!` → `Бродяг`), Г.мн. on `-ов` → no flag (`круг/и` → `Кругов`). For `has neuter` the flag is **inverted** (`яблок/и` → `Яблок`, so the zero-ending neuter needs no flag; `очк/и!` → `Очков`). For `has female` the flag does not affect the genitive plural at all (`душ/и!` → `Душ`, and `ветк/и` → `Ветк` with or without it). All three `-и` rows return the same nominative, so `!` and `!!` land in the same arm and `!!!` walks past the group and prints `?`.
  A flag where nothing competes is **not** harmless: the name silently moves onto the next row and prints a plausible but non-existent ending with no `?` at all (`дом/!` → Т.п. `домым`, `меш/ок!` → `мешым`), so such spellings are invisible to a `?` sweep.

### Two code paths for declension

1. **`CCase(obj, csID, ucase)`** — used when **printing** object names in a given case. Called via print rules like `(cAcc)`, `(cGen)`, etc. defined in `Russian.h`.
2. **`LanguageRefers(obj, wnum)`** — used by the **parser** to match player input against objects. Checks if a typed word matches an object in the current grammatical case.

Print the case forms for animate masculine nouns from the tables; e.g. **Евгений** / **Василий** (SM class 3, written `евгени/й`) need `has animate` so accusative prints **Евгения**, not **Евгений**; inanimate `-ий` nouns (e.g. **литий**) keep accusative = nominative (`-ий`). The Acc→Gen logic lives **inside the `*_Req` tables** (their `csAcc` arms take an `animate` argument, and `PL_Req` redirects `csAcc` → `csGen` at the top of the function) — neither `CCase` nor `LanguageRefers` redirects the case itself.

### Custom attributes for declension

- **`fem_grammar`** — forces feminine declension pattern (SF_Req) on a non-female object. Used for masculine nouns that decline like feminine (e.g. "дядя", "мишка"). Does NOT work for regular masculine consonant-stem nouns — produces garbled output.
- **`anim_grammar`** (added for #25) — triggers animate-style Acc→Gen redirect without the `animate` attribute's game logic side effects. Use on masculine objects that should decline as animate but remain takeable/manipulable (e.g. toy animals, figurines, birds).
- **`casegen`** property — optional custom case-ending generator function on individual objects, for irregular declension.

### Relative pronouns in object listings (WHOM__TX / WHICH__TX)

When the library lists room contents, objects with children (supporters with items on them, open containers with items inside) get a parenthetical like "(на которой находится X)" or "(где находятся X и Y)".

This is controlled by `ListMiscellany` messages 19-22 in `Russian.h` and the constants `WHOM__TX`/`WHICH__TX`:

| Msg | Context | Preposition | Case of "который" |
|-----|---------|-------------|-------------------|
| 19 | terse supporter | "на " | prepositional → `WhomTX` |
| 20 | verbose supporter | "на " | prepositional → `WhomTX` |
| 21 | terse container | — | uses "где " (no pronoun) |
| 22 | verbose container | "внутри " | genitive → `WhomTXGen` |

**Key design decision**: `WHOM__TX` and `WHICH__TX` are set to empty strings `""` in `Russian.h`. The relative pronouns are printed directly inside messages 19-22, which have access to the object `x1` for gender agreement. This avoids changes to `verblibm.h` and `English.h`.

**Print rule functions** in `RusMCE.h` for "который" in different cases:

| Function | Case | m/n | f | pl |
|----------|------|-----|---|-----|
| `WhomTX` | prepositional | котором | которой | которых |
| `WhomTXGen` | genitive | которого | которой | которых |
| `WhomTXIns` | instrumental | которым | которой | которыми |

`WhomTXIns` is defined but not currently used (message 20 was changed from "над" to "на", so it uses `WhomTX`). It's available if a future change needs instrumental case.

### Plural animate Acc→Gen redirect

Plural animate nouns (`has pluralname animate`) get the Acc→Gen redirect, same as singular masculine animate. Since PR #15 the redirect is **not** in `CCase` or `LanguageRefers` any more — it lives at the top of `PL_Req`:

```
if (animate && csID == csAcc) {
  csID = csGen;
}
```

This applies regardless of the object's gender attribute — `male`, `female`, or `neuter` plurals all get the redirect if they are `animate` (or `anim_grammar`). Singular tables handle it per row instead: their `csAcc` arms take the same `animate` argument and return the genitive-style ending (`SM_Req` row 0 → `а//`, row 3 → `й//` stays, and so on).

`CCase` computes that argument once, from the object: `animate = obj has animate || obj has anim_grammar;`. `EndingLookup` cannot read the object, so it takes the cheaper route and calls every table row **twice**, once with `animate` false and once with it true — the accepted price is that an inanimate plural also matches genitive-plural spellings under the accusative (see "Accepted parser permissiveness" below).

### Parser: verb recognition and case grammar

`LanguageIsVerb` recognizes Russian verbs by decomposing them into optional prefix + stem + optional suffix. For example, "осмотреть" → prefix "о" + stem "смотр" + suffix "еть". The prefix list is in `IsVerbPrefix`, the suffix validation in `IsVerbSuffix`. The stem is looked up in the dictionary.

Verb grammar lines use case-specific token functions like `cAcc_noun`, `cNom_noun`, `cGen_noun` (defined in RussiaG.h). These call `c_token(TOKEN_TYPE, csID)` which sets the global `csLR` to the requested case before parsing the noun phrase. `LanguageRefers` then uses `csLR` to determine which endings to accept.

Important: grammar lines with bare `noun`/`multi` (no case prefix) leave `csLR == 0`. In `EndingLookup`, `csID == 0` means "any case is acceptable" — the parser will match any valid ending. This is why "взять жителей" works even without the Acc→Gen fix: the `Take` verb has `* multi -> Take` which is caseless.

### Parser: EndingLookup permissiveness

`EndingLookup` tries ALL four gender/number tables (SM_Req → SF_Req → SN_Req → PL_Req) regardless of the object's actual gender. This means a zero-length ending (stem = full dictionary word) matches any case that has a zero ending in ANY table — notably nominative/accusative in SM_Req class 0. This is why bare stems like "существ" parse successfully even in accusative context via the `cNom_noun` grammar path.

### Accepted parser permissiveness (do not "fix" these)

These behaviours are **deliberate**, measured, and pinned or reasoned about in `REVIEW.md` (A14/A15/A18). A future reader is expected to mistake them for bugs; they are not up for repair without new evidence, because each candidate repair was shown to lose correct forms instead:

- **Genitive plural is accepted where the accusative is required, for inanimate `pluralname` objects**: `осмотреть столов`, `домов`, `листов`, `шкафов`, `кругов`, `морей`, `экипажей`, `камней`, `полов` all resolve. This follows from the double `animate` pass in `EndingLookup` combined with `PL_Req`'s `csAcc` → `csGen` redirect, and it stays because the alternative (deriving `animate` from the object at parse time) produces false *rejections* of correct forms, which are unrecoverable for a game author while false acceptances are not. Do not "optimise" `EndingLookup` down to a single `animate` pass — that reintroduces the loss.
- **Truncated stems and arbitrary tails can match** (`взять отверст`, `взять отверсти` both find `"отверсти/е"`), for the same reason as above. Consequence for test writing: a command being *understood* proves nothing about declension; check printing separately with `мета! форм`, and check parsing with a verb whose grammar line carries the case token you mean.
- **A `casegen` object prints per its own function but is matched by the tables** — `EndingLookup` does not consult `casegen`. Printing and parsing can therefore disagree for irregular objects (see `demos/AliceR.inf` `Kitten`).

### Breaking changes authors must handle (v0.10 slot contract)

- Slots that were table *hacks* were deleted: `-ия`, `-ие`, `-ья`, `-ии` no longer exist as endings. Rewrite such names so the removed letters belong to the stem: `"станц/ия"` → `"станци/я"`, `"чудо-растен/ие"` → `"чудо-растени/е"`, `"лист/ья"` → `"листь/я!"`, `"известняков/ые образован/ия"` → `"…образовани/я!!"`.
- In `name`, **replace** the old stem with the new one; do not add it alongside. `'растен' 'растени'` keeps a dead stem that also collides by truncation (see the 12-character rule above).
- Spellings that used to parse are now rejected (this is intended): e.g. `осмотреть листья` against `"лист/ья"`. But note the asymmetry: a *caseless* grammar line still finds the object and then prints a broken name (`взять листья` → `Лист?`), so migrate every slot in a game, not only the ones whose commands stopped working.
- Adjectives on `-ий` take the slot `/ий` with **no** flag; nouns on `-ий` take `/й`. Orthography picks the class after `г/к/х` and `ж/ш/ч/щ`: masculine `-ий` (`русск/ий`), neuter `-ое` (`русск/ое`), feminine `-ая/‑яя`, plural `-ие`. `русск/ый`, `русск/ее`, `тих/ый` are not "unsupported" — they are not Russian words.
- A `name` stem that begins with an uppercase letter (`name 'Евгени'`) makes the object unreachable for the whole parser, including `взять`. Use a lowercase stem, or add a lowercase duplicate (`name 'Онегин' 'онегин'`) if you want the dictionary word to look capitalized.

### Declension table limitations

The PL_Req table does not cover all genitive plural patterns. In particular:
- **Fleeting vowels** (e.g. "кошка" → gen pl "кошек") cannot be represented — 'ек' is not a standard ending in any table. Objects with such patterns need a `casegen` property for correct genitive forms.
- **Zero genitive plural** (e.g. "окно" → gen pl "окон") works for parsing only when the stem equals the full word, via the cNom_noun fallback, not via Acc→Gen redirect.

## Modifying the library

### Principle: avoid changes to shared files

`verblibm.h`, `parserm.h`, and `English.h` are shared with the upstream Inform 6 library. Changes to Russian behavior should be confined to `Russian.h` and `RusMCE.h` wherever possible. Techniques:

- Override behavior inside `ListMiscellany` / `LanguageLM` message handlers in `Russian.h` (they receive the object as `x1`)
- Set constants like `WHOM__TX` / `WHICH__TX` to empty strings and handle the logic inside the message handlers instead
- Add print rule functions to `RusMCE.h` (like `SAEnd`, `VEnd`, `WhomTX`) that can be called from `Russian.h`

## Demo Games

- `demos/Heidi.inf` — simple example game ("Хейди"), Russian translation of Roger Firth's Heidi tutorial. The bird object uses `has male anim_grammar` for correct accusative declension while remaining takeable.

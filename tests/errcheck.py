"""LOCAL PATCH (review D6): make interpreter runtime errors fail a regtest.

regtest.py only compares transcript text against the golden file, so a line like

    [** Programming error: tried to find the "parent" of <illegal object number 2> **]

is accepted as ordinary golden output and the suite stays green while the engine
is broken.

Load it with regtest.py's stock hook, so regtest.py itself stays unpatched:

    python3 ./regtest.py _Tests/foo.test --checkclass=errcheck.py

Classes from --checkclass files are inserted at the head of checkclasses
(regtest.py:1112), i.e. they see each check line before the stock classes do.
The two classes below claim exactly the lines RegExpCheck and LiteralCheck would
have claimed, keep the stock golden match untouched, and additionally fail when
the transcript window of that same command contains a runtime-error marker.
accept_output() resets storywin for every command (regtest.py:600), so the
window is precisely one command's output -- errors from an earlier command
cannot contaminate a later check.

The error test is deliberately applied in eval(), not subeval(): Check.eval()
negates whatever subeval() returns when the check is marked "{invert}" or "!"
(regtest.py:292), so an error reported from subeval() would turn into a PASS on
an inverse check. Overriding eval() and consulting Check.eval() keeps the stock
inverse semantics for the golden match while keeping the error a hard failure.
"""

import re
import sys

# regtest.py has no `if __name__ == '__main__':` guard: option parsing, test
# parsing and the whole run loop execute at module level. `from regtest import …`
# therefore loads a SECOND copy of the harness and runs the entire suite again
# inside this import -- every suite took twice as long and printed every test
# name twice. regtest.py normally runs as the script, so its classes already
# live in __main__; take them from there and do not import the module at all.
#
# Safe here because parse_checkfile() runs after the class definitions
# (regtest.py:1331, classes at :226+). The import fallback only applies if this
# module is loaded by something other than a running regtest.py -- and note that
# in that case the import runs regtest's suite as a side effect.
_main = sys.modules.get('__main__')
_NEEDS = ('Check', 'LiteralCheck', 'RegExpCheck', 'checkclasses')
if all(hasattr(_main, n) for n in _NEEDS):
    Check = _main.Check
    LiteralCheck = _main.LiteralCheck
    RegExpCheck = _main.RegExpCheck
else:
    from regtest import LiteralCheck, RegExpCheck, Check

# Glulx/cheapglk engine diagnostics, plus Inform's Library error numbering.
BADPAT = re.compile(
    r'\[\*\*|\*\*\]|Fatal error|Library error|Programming error'
)


# Markers that make a golden line an *intentional* transcription of an engine
# error. A check quoting one of these pins a known defect instead of hiding it.
PINMARKS = ('**', 'Programming error', 'Library error', 'Fatal error')


# Windows whose engine error has been acknowledged by a golden line. Keyed by
# id() of the transcript window and holding the list itself: every check of one
# command is handed the very same storywin list object (accept_output() assigns
# it once per command, regtest.py:600), and keeping a strong reference stops
# CPython from recycling that id onto a later, unrelated window. The cost is one
# retained list per deliberately pinned command.
_pins = {}


def _pin(lines):
    _pins[id(lines)] = lines


def _pins_error(txt):
    """True if the expected check text itself quotes an engine error.

    Backslashes are dropped so a regular-expression check written as
    "/^\\[\\*\\* Programming error" counts too. Without this escape hatch a known
    defect could not be pinned at all: the gate would refuse the very line that
    documents it (REVIEW.md C5 is such a case).

    A pinned line acknowledges the error for the WHOLE command, so the command's
    remaining checks may assert the rest of that output normally. Consequence of
    evaluating checks in golden order: the acknowledging line must be the first
    check of that command, otherwise an earlier check has already failed.
    """
    t = txt.replace('\\', '')
    for mark in PINMARKS:
        if mark in t:
            return True
    return False


def _bad(lines):
    """Return a failure string if any line looks like an engine error."""
    for ln in lines:
        if BADPAT.search(ln):
            return 'engine error in transcript: %s' % (ln.strip()[:70],)
    return None


class ErrorFreeCheckMixin:
    """Remember the lines just matched, then fail on engine errors."""

    _seen = ()

    def eval(self, state):
        # Stock behaviour first: golden match, {invert}, {vital}.
        res = Check.eval(self, state)
        if res:
            return res
        if _pins_error(self.ln):
            _pin(self._seen)
            return None
        if id(self._seen) in _pins:
            return None
        return _bad(self._seen)


class ErrorFreeRegExpCheck(ErrorFreeCheckMixin, RegExpCheck):
    @classmethod
    def buildcheck(cla, ln, args):
        # regtest.py:308 builds a literal RegExpCheck instead of cla(...), so
        # merely subclassing it is not enough: the stock factory would hand back
        # a plain ungated RegExpCheck. Mirror the factory here, with cla.
        if not ln.startswith('/'):
            return None
        return cla(ln[1:].strip(), **args)

    def subeval(self, lines):
        self._seen = lines
        return RegExpCheck.subeval(self, lines)


class ErrorFreeLiteralCheck(ErrorFreeCheckMixin, LiteralCheck):
    @classmethod
    def buildcheck(cla, ln, args):
        # Hand regex, {count=}, {hyperlink=}, {image=} and {json } lines back to
        # the stock classes; this class only replaces plain literal checks.
        # addcheck() has already peeled "{invert}"/"{vital}"-style prefixes, so
        # a leading brace here means one of the brace formats below.
        if ln.startswith('/') or ln.startswith('{'):
            return None
        if ln.find('<span') >= 0:
            return None
        return cla(ln, **args)

    def subeval(self, lines):
        self._seen = lines
        return LiteralCheck.subeval(self, lines)

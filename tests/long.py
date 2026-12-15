#!/usr/bin/env python3
"""The long run (Windows): the real app, the signed-in account, live add-ons.

    bash tests/long.sh                 # quick suite, build, then this
    python tests/long.py [case ...]    # only these cases
    NUVIO_SUBS="pt-PT,en"              # subtitle languages for the run (the
                                       # default); no setting is changed
    python tests/long.py --self-test   # the redaction filter

Each case starts build/windows-test/Nuvio.exe muted, opens a title through the app's
key door (/tmp/nuvio-key, main.c) and reads the app's log. It plays for real:
the titles land in the account's history. The stream and subtitle memory files
are put back afterwards, so every run ranks afresh. The raw log holds add-on links, so it
is only ever printed through redact() and is deleted after the secrets scan.
Reports: build/longtest/<case>.log (redacted) and the summary on stdout.
"""
import glob
import os
import re
import subprocess
import sys
import threading
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
APP = os.path.join(ROOT, "build", "windows-test", "Nuvio.exe")
OUT = os.path.join(ROOT, "build", "longtest")
RAW = os.path.join(OUT, "raw.log")
# fopen("/tmp/nuvio-key") in the app is <drive of its folder>:\tmp\nuvio-key
KEY = os.path.splitdrive(ROOT)[0] + "\\tmp\\nuvio-key"
DATA = os.environ.get("NUVIO_DADOS") or os.path.join(os.environ.get("LOCALAPPDATA", ""), "Nuvio")

SECRET = []   # exact values from the data folder, never printed


# What a test play would otherwise leave behind: the remembered streams and
# subtitles (R23) and the dead-link marks. All local, none synced.
MEMORY = ("fontepref-p*.txt", "fontepref-auto-p*.txt", "legmemoria-p*.txt", "fontesmortas-*.txt")


def memory():
    """{path: bytes} of the memory files as they are now."""
    paths = [p for pattern in MEMORY for p in glob.glob(os.path.join(DATA, pattern))]
    return {p: open(p, "rb").read() for p in paths}


def restore(before):
    for p in memory():
        if p not in before:
            os.remove(p)
    for p, data in before.items():
        with open(p, "wb") as f:
            f.write(data)


def load_secrets():
    for name in ("sessao.txt", "perfis.txt", "conta-addons-p1.json", "conta-addons-aplicados-p1.json"):
        try:
            text = open(os.path.join(DATA, name), encoding="utf-8", errors="replace").read()
        except OSError:
            continue
        if name == "sessao.txt":
            SECRET.extend(line.strip() for line in text.splitlines() if len(line.strip()) >= 12)
        SECRET.extend(re.findall(r"[\w.%+-]+@[\w.-]+\.[A-Za-z]{2,}", text))
        SECRET.extend(u for u in re.findall(r'"url":"([^"]+)"', text) if len(u) >= 12)


def redact(line):
    for value in SECRET:
        line = line.replace(value, "<secret>")
    line = re.sub(r"[a-zA-Z][\w+.-]*://[^\s'\"\]]+", "<url>", line)
    line = re.sub(r"[\w.%+-]+@[\w.-]+\.[A-Za-z]{2,}", "<email>", line)
    line = re.sub(r"(host(?:_final)?=)\S+", r"\1<host>", line)
    line = re.sub(r"\?\S*=\S+", "?<query>", line)
    line = re.sub(r"[A-Za-z0-9_+/=-]{24,}", "<long>", line)
    return re.sub(r"\b[0-9a-f]{8,}\b(?:-[0-9a-f]+)*", "<id>", line)


def self_test():
    for bad in ("GET https://a.example/abc/manifest.json", "who me@example.com",
                "key=" + "A1b2" * 10, "x?token=zz1", "host=cdn.example", "me.0f9a8b7c-12"):
        out = redact(bad)
        assert not re.search(r"example|A1b2A1b2|zz1|0f9a8b7c", out), out
    assert redact("[check] stream 1: answers") == "[check] stream 1: answers"


def running():
    out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq Nuvio.exe"],
                         capture_output=True, text=True, errors="replace").stdout
    return "Nuvio.exe" in out


class App:
    def __init__(self):
        if running():
            sys.exit("Nuvio is already open: close it first (two copies would share the account data).")
        for f in (RAW, KEY):
            if os.path.exists(f):
                os.remove(f)
        env = dict(os.environ, NUVIO_LOG=RAW, NUVIO_MPV_AO="null", ANGLE_DEFAULT_PLATFORM="gl")
        env.setdefault("NUVIO_SUBS", "pt-PT,en")
        self.start = time.monotonic()
        self.lines = []   # (seconds since start, raw line)
        self.lock = threading.Lock()
        self.proc = subprocess.Popen([APP], cwd=ROOT, env=env,
                                     stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        self.done = False
        self.tail = threading.Thread(target=self._tail, daemon=True)
        self.tail.start()

    def _tail(self):
        pos, rest = 0, b""
        while True:
            try:
                with open(RAW, "rb") as f:
                    f.seek(pos)
                    data = f.read()
            except OSError:
                data = b""
            pos += len(data)
            *new, rest = (rest + data).split(b"\n")
            now = time.monotonic() - self.start
            with self.lock:
                self.lines += [(now, x.decode("utf-8", "replace").rstrip()) for x in new]
            if self.done and not data:
                return
            time.sleep(0.1)

    def find(self, pattern, since=0):
        with self.lock:
            return [(t, line) for t, line in self.lines if t >= since and re.search(pattern, line)]

    def wait(self, pattern, seconds, since=0):
        end = time.monotonic() + seconds
        while time.monotonic() < end and self.proc.poll() is None:
            hit = self.find(pattern, since)
            if hit:
                return hit[0]
            time.sleep(0.2)
        return None

    def settle(self, pattern, quiet, most):
        """Wait until no new line matches for `quiet` seconds, `most` at the longest."""
        begin = time.monotonic() - self.start
        while self.proc.poll() is None:
            now = time.monotonic() - self.start
            hits = self.find(pattern, begin)
            if now - (hits[-1][0] if hits else begin) >= quiet or now - begin >= most:
                return
            time.sleep(0.5)

    def now(self):
        return time.monotonic() - self.start

    def key(self, *keys, pause=1.0):
        for k in keys:
            os.makedirs(os.path.dirname(KEY), exist_ok=True)
            with open(KEY, "w", newline="\n") as f:
                f.write(k + "\n")
            time.sleep(pause)

    def close(self):
        """True = the app was still running and closed when asked."""
        alive = self.proc.poll() is None
        if alive:
            self.key("sair")   # an invisible window cannot be asked to close from outside
            try:
                self.proc.wait(30)
            except subprocess.TimeoutExpired:
                alive = False
                self.proc.kill()
                self.proc.wait()
        self.done = True
        self.tail.join(5)
        return alive


NOISE = r"FPS=|\[(swap|quadros|perf|tex|tex-trace|quadro|quadro-des|vidro-quadro|tpath)\]"


def report(app, name):
    path = os.path.join(OUT, name + ".log")
    with app.lock, open(path, "w", encoding="utf-8") as f:
        for t, line in app.lines:
            if not re.search(NOISE, line):
                f.write("%7.1f %s\n" % (t, redact(line)))
    return path


def secrets_scan():
    r = subprocess.run([r"C:\Program Files\Git\bin\bash.exe", "tests/secrets.sh"], cwd=ROOT,
                       env=dict(os.environ, NUVIO_LOG=RAW.replace("\\", "/")), capture_output=True, text=True)
    return redact(r.stdout.strip())


def open_title(app, title, result):
    """Past the profile screen to the title's page. True = it is on screen."""
    # "Who is watching" comes first: OK takes the profile already active.
    time.sleep(6)
    app.key("ok")
    if not app.wait(r"\[perfis\] perfil ativo", 15):
        result.append(("?", "the profile screen did not answer to OK"))
        return False
    app.wait(r"manifestos lidos", 30)
    time.sleep(3)
    app.key("abrir:" + title)
    # a title not in the catalogue is fetched first: OK before that lands on Home
    if not app.wait(r"detalhe: foco/abertura id=" + title, 30):
        result.append(("?", "the title page did not open"))
        return False
    time.sleep(1)
    return True


def play(app, title, result):
    """Open the title, press Play, wait for picture, then for the checks to end."""
    if not open_title(app, title, result):
        return False
    asked = app.now()
    app.key("ok")
    # a title page trailer that has started takes the first key for itself
    if not app.wait(r"\[fonte\] decisao", 20, asked):
        app.key("ok")
    picked = app.wait(r"\[fonte\] selector: ", 40, asked)
    if not picked:
        result.append(("app", "no stream was chosen within 60 s of pressing Play"))
        return False
    if "(no stream)" in picked[1]:
        result.append(("provider", "no add-on stream to play"))
        return False
    if not app.wait(r"\[player\] (tocando|pronto) em", 90, asked):
        result.append(("?", "a stream was chosen but no picture within 90 s"))
        return False
    app.settle(r"\[(check|legenda)\]|\[fonte\] selector", 60, 300)
    return True


def timings(app):
    """Seconds from the choice to the 1st, 4th and 10th stream checked."""
    chosen, again = app.find(r"\[fonte\] selector: "), []
    if chosen:   # only the first playback: up to the next choice (next episode)
        again = [t for t, _ in app.find(r"\[fonte\] decisao", chosen[0][0] + 0.1)]
    done = [t for t, _ in app.find(r"\[check\] stream \d+: ", chosen[0][0] if chosen else 0)
            if not again or t < again[0]]
    if not chosen or not done:
        return "no stream checked"
    at = ["stream %d at %.1f s" % (k, done[k - 1] - chosen[0][0]) for k in (1, 4, 10) if len(done) >= k]
    return "%d checked; %s" % (len(done), ", ".join(at))


def judge(app, result):
    for _, line in app.find(r"\[fonte\] playback failure"):
        result.append(("provider", redact(line)))
    # a move on after a failure is the app working: say what the provider did
    for at, line in app.find(r"\[fonte\] selector: .*\(failed\)"):
        why = app.find(r"duracao incompat|playback failure|sem sinal de abertura|\[video\] erro|"
                       r"\[check\] stream \d+: no answer", max(0, at - 30))
        why = [x for x in why if x[0] <= at]
        result.append(("note", "provider: %s (%s)" % (redact(line), redact(why[-1][1]) if why else "no reason logged")))
    # R14/R19 move to a stream for its level: its subtitle must then be chosen
    moved = app.find(r"\[fonte\] selector: \d+ -> \d+, level \d+$")
    if moved and not app.find(r"\[legenda\] automatica", moved[-1][0]):
        result.append(("app", "R17: no subtitle chosen again after the switch to a better stream"))
    # R17: a second-language pick must give way to a main one confirmed later
    picks, first = app.find(r"\[legenda\] automatica: \w+ \d+"), app.find(r"\[check\] stream \d+: ")
    if picks and first and not moved and re.search(r"nivel [246]\b", picks[-1][1]):
        stream = re.search(r"stream (\d+)", first[0][1]).group(1)
        main = os.environ.get("NUVIO_SUBS", "pt-PT,en").split(",")[0]
        if app.find(r"\[check\] stream %s, %s subtitle \d+: in sync" % (stream, main), picks[-1][0]):
            result.append(("app", "R17: a %s subtitle was confirmed in sync after a second-language one "
                                  "was picked, and did not replace it" % main))
    for _, line in app.find(r"No stream with original language|\[mem\] fonte falhou|\[video\] libmpv failed"):
        result.append(("?", redact(line)))


def case_film(title):
    def run(app, result):
        play(app, title, result)
    return run


def case_memory(title):
    def run(app, result):
        if not play(app, title, result):
            return
        if not app.find(r"\[fonte\] preferida de .* (na posicao|posicao)"):
            result.append(("app", "R23: the remembered stream was not used (no 'preferida' line)"))
        for _, line in app.find(r"\[fonte\] selector: \d+ -> \d+"):
            result.append(("?", "R23: the remembered stream was left: " + redact(line)))
    return run


def case_next_episode(title):
    def run(app, result):
        if not play(app, title, result):
            return
        time.sleep(6)                       # controls hide
        mark = app.now()
        app.key("down", "right", "ok")      # button row, "next episode", press it
        if not app.wait(r"\[fonte\] selector: ", 60, mark):
            result.append(("?", "next episode: the button press led to no new choice"))
            return
        if not app.wait(r"\[fonte\] next: |\[fonte\] selector: ", 5, mark):
            result.append(("?", "next episode: no choice logged"))
        if not app.wait(r"\[player\] (tocando|pronto) em", 90, mark):
            result.append(("?", "next episode: no picture within 90 s"))
            return
        app.settle(r"\[(check|legenda)\]|\[fonte\] selector", 35, 180)
    return run


def case_hand_pick(title):
    """R5: the third entry of the Sources sheet; nothing above it is used after."""
    def run(app, result):
        if not open_title(app, title, result):
            return
        app.key("ok:hold", pause=12)      # long OK on Play opens the sheet
        app.key("down", "down", "ok")
        picked = app.wait(r"\[fonte\] hand pick: \d+", 20)
        if not picked:
            result.append(("?", "no stream was picked from the Sources sheet"))
            return
        if not app.wait(r"\[player\] (tocando|pronto) em", 90):
            result.append(("?", "the picked stream gave no picture within 90 s"))
        app.settle(r"\[(check|legenda)\]|\[fonte\] selector", 60, 180)
        first = int(picked[1].rsplit(" ", 1)[1])
        for pattern in (r"\[check\] stream (\d+)[:,]", r"\[fonte\] selector: \d+ -> (\d+)"):
            for _, line in app.find(pattern, picked[0]):
                if int(re.search(pattern, line).group(1)) < first:
                    result.append(("app", "R5: went above the hand pick: " + redact(line)))
    return run


# name, case. Titles absent from the account's progress when this was written.
CASES = [
    ("film-korean", case_film("tt6751668")),        # original language is neither setting
    ("film-korean-again", case_memory("tt6751668")),
    ("film-english", case_film("tt0061512")),
    ("film-french", case_film("tt0211915")),
    ("series-next", case_next_episode("tt5753856")),
    ("film-italian", case_film("tt0118799")),
    ("hand-pick", case_hand_pick("tt0046912")),
]


def run_case(name, case):
    app, result = App(), []
    try:
        case(app, result)
        if app.proc.poll() is not None:
            result.append(("app", "the app exited by itself, code %s" % app.proc.returncode))
        judge(app, result)
        result.append(("note", timings(app)))
    finally:
        if not app.close() and app.proc.returncode != 0:
            result.append(("note", "the app had to be killed or had already exited"))
        path = report(app, name)
        scan = secrets_scan()
        if "account data" in scan and "FAIL" in scan:
            result.append(("app", scan))
        if os.path.exists(RAW):
            os.remove(RAW)
    return result, path


def main(names):
    self_test()
    if names == ["--self-test"]:
        return print("redaction: ok")
    load_secrets()
    os.makedirs(OUT, exist_ok=True)
    tmp = os.path.dirname(KEY)
    had_tmp = os.path.isdir(tmp)
    tmp_before = set(glob.glob(os.path.join(tmp, "nuvio-*")))
    failed = 0
    if running():
        sys.exit("Nuvio is already open: close it first.")
    before = memory()
    try:
        for name, case in CASES:
            if names and name not in names:
                continue
            start = memory()
            for attempt in (1, 2):
                if attempt == 2:
                    restore(start)   # or the retry replays try 1's pick without ranking
                result, path = run_case(name, case)
                bad = [r for r in result if r[0] != "note"]
                print("%s %s (try %d)  log: %s" % ("FAIL" if bad else "ok  ", name, attempt, path), flush=True)
                for label, why in result:
                    print("     [%s] %s" % (label, why), flush=True)
                if not bad:
                    break
                if attempt == 1:
                    os.replace(path, path.replace(".log", ".try1.log"))
            failed += bool(bad)
    finally:
        restore(before)
        if os.path.exists(KEY):
            os.remove(KEY)
        for f in set(glob.glob(os.path.join(tmp, "nuvio-*"))) - tmp_before:   # the app's own /tmp files
            os.remove(f)
        if not had_tmp and os.path.isdir(tmp) and not os.listdir(tmp):
            os.rmdir(tmp)
    print("long run: %d case(s) failed" % failed)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

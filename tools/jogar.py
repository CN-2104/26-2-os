#!/usr/bin/env python3
"""Driver de terminal (pty 80x24 + pyte) para testar a Barbearia do Sono."""

from __future__ import annotations

import fcntl
import importlib.util
import locale
import os
import pty
import re
import select
import signal
import struct
import subprocess
import sys
import termios
import time
from collections import namedtuple
from pathlib import Path
from typing import Any

import pyte
from pyte import graphics as pyte_g
from pyte import modes as pyte_mo

# Tamanho do terminal virtual (padrão 80x24, o mínimo do jogo).
# JOGAR_COLS/JOGAR_ROWS testam o layout em terminais maiores.
COLS = int(os.environ.get("JOGAR_COLS", "80"))
ROWS = int(os.environ.get("JOGAR_ROWS", "24"))

KEY_MAP = {
    "ENTER": "\r",
    "RETURN": "\r",
    "SPACE": " ",
    "ESC": "\x1b",
    "TAB": "\t",
}


class CharDim(
    namedtuple(
        "CharDim",
        [
            "data",
            "fg",
            "bg",
            "bold",
            "italics",
            "underscore",
            "strikethrough",
            "reverse",
            "blink",
            "dim",
        ],
    )
):
    __slots__ = ()

    def __new__(
        cls,
        data: str,
        fg: str = "default",
        bg: str = "default",
        bold: bool = False,
        italics: bool = False,
        underscore: bool = False,
        strikethrough: bool = False,
        reverse: bool = False,
        blink: bool = False,
        dim: bool = False,
    ) -> CharDim:
        return super().__new__(
            cls,
            data,
            fg,
            bg,
            bold,
            italics,
            underscore,
            strikethrough,
            reverse,
            blink,
            dim,
        )


class ScreenDim(pyte.Screen):
    """Subclasse de pyte.Screen que também registra SGR 2 (A_DIM)."""

    @property
    def default_char(self) -> CharDim:
        reverse = pyte_mo.DECSCNM in self.mode
        return CharDim(data=" ", fg="default", bg="default", reverse=reverse)

    def erase_in_display(self, how: int = 0, *args: Any, **kwargs: Any) -> None:
        # O pyte só apaga as células que já existem na linha. Linhas nunca
        # escritas ficavam sem a cor de fundo que o ncurses manda no ED.
        if how == 0:
            linhas = range(self.cursor.y + 1, self.lines)
        elif how == 1:
            linhas = range(self.cursor.y)
        else:
            linhas = range(self.lines)
        self.dirty.update(linhas)
        for y in linhas:
            linha = self.buffer[y]
            for x in range(self.columns):
                linha[x] = self.cursor.attrs
        if how in (0, 1):
            self.erase_in_line(how)

    def select_graphic_rendition(self, *attrs: int) -> None:
        if not attrs or attrs == (0,):
            self.cursor.attrs = self.default_char
            return

        replace: dict[str, Any] = {}
        attrs_list = list(reversed(attrs))

        while attrs_list:
            attr = attrs_list.pop()
            if attr == 0:
                replace.update(self.default_char._asdict())
            elif attr == 2:
                replace["dim"] = True
            elif attr == 22:
                replace["bold"] = False
                replace["dim"] = False
            elif attr in pyte_g.FG_ANSI:
                replace["fg"] = pyte_g.FG_ANSI[attr]
            elif attr in pyte_g.BG_ANSI:
                replace["bg"] = pyte_g.BG_ANSI[attr]
            elif attr in pyte_g.TEXT:
                attr_str = pyte_g.TEXT[attr]
                replace[attr_str[1:]] = attr_str.startswith("+")
            elif attr in pyte_g.FG_AIXTERM:
                replace["fg"] = pyte_g.FG_AIXTERM[attr]
            elif attr in pyte_g.BG_AIXTERM:
                replace["bg"] = pyte_g.BG_AIXTERM[attr]
            elif attr in (pyte_g.FG_256, pyte_g.BG_256):
                key = "fg" if attr == pyte_g.FG_256 else "bg"
                try:
                    n = attrs_list.pop()
                    if n == 5:
                        m = attrs_list.pop()
                        replace[key] = pyte_g.FG_BG_256[m]
                    elif n == 2:
                        replace[key] = "{0:02x}{1:02x}{2:02x}".format(
                            attrs_list.pop(), attrs_list.pop(), attrs_list.pop()
                        )
                except IndexError:
                    pass

        self.cursor.attrs = self.cursor.attrs._replace(**replace)


def load_tela_png() -> Any:
    """Carrega tools/tela_png.py mesmo quando python3 é executado com -I."""
    mod_path = Path(__file__).resolve().parent / "tela_png.py"
    spec = importlib.util.spec_from_file_location("tela_png", mod_path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"não foi possível carregar {mod_path}")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def choose_utf8_locale() -> str:
    for candidate in ("C.UTF-8", "en_US.UTF-8", "pt_BR.UTF-8"):
        try:
            locale.setlocale(locale.LC_CTYPE, candidate)
            return candidate
        except locale.Error:
            continue
    return "en_US.UTF-8"


def parse_text_and_number(arg: str) -> tuple[str, float]:
    parts = arg.rsplit(None, 1)
    if len(parts) != 2:
        raise ValueError(f"esperava 'TEXTO TEMPO', recebeu: {arg!r}")
    text, num_str = parts
    if len(text) >= 2 and text[0] == text[-1] and text[0] in ("'", '"'):
        text = text[1:-1]
    return text, float(num_str)


class Driver:
    def __init__(self, bin_path: str, out_dir: str, game_args: list[str]) -> None:
        self.out_dir = Path(out_dir)
        self.out_dir.mkdir(parents=True, exist_ok=True)
        self.screen = ScreenDim(COLS, ROWS)
        self.stream = pyte.ByteStream(self.screen)
        self.tela_png = load_tela_png()

        master, slave = pty.openpty()
        fcntl.ioctl(slave, termios.TIOCSWINSZ, struct.pack("HHHH", ROWS, COLS, 0, 0))

        loc = choose_utf8_locale()
        env = os.environ.copy()
        env["TERM"] = os.environ.get("JOGAR_TERM", "xterm-256color")
        env["LANG"] = loc
        env["LC_ALL"] = loc
        env["NCURSES_NO_UTF8_ACS"] = "1"

        self.proc = subprocess.Popen(
            [bin_path, *game_args],
            stdin=slave,
            stdout=slave,
            stderr=slave,
            env=env,
            close_fds=True,
            start_new_session=True,
        )
        os.close(slave)
        self.fd = master
        self.eof = False

    def screen_text(self) -> str:
        return "\n".join(self.screen.display)

    def pump(self, duration: float, *, parar_quando_ocioso: bool = False) -> None:
        deadline = time.monotonic() + max(0.0, duration)
        while True:
            remaining = deadline - time.monotonic()
            if remaining <= 0 and duration > 0:
                break
            timeout = min(0.015 if parar_quando_ocioso else 0.05, max(0.0, remaining))
            if self.eof:
                if remaining > 0 and not parar_quando_ocioso:
                    time.sleep(timeout)
                    continue
                break
            try:
                ready, _, _ = select.select([self.fd], [], [], timeout)
            except (OSError, ValueError):
                self.eof = True
                break
            if ready:
                try:
                    data = os.read(self.fd, 65536)
                except OSError:
                    self.eof = True
                    continue
                if not data:
                    self.eof = True
                    continue
                self.stream.feed(data)
            elif parar_quando_ocioso:
                break
            if duration <= 0:
                break

    def send(self, text: str) -> None:
        if self.eof or self.proc.poll() is not None:
            return
        try:
            os.write(self.fd, text.encode("utf-8"))
        except OSError:
            self.eof = True

    def snap(self, name: str) -> Path:
        self.pump(0.15, parar_quando_ocioso=True)
        path = self.out_dir / f"{name}.txt"
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(self.screen_text() + "\n", encoding="utf-8")
        return path

    def png(self, name: str) -> tuple[Path, Path | None]:
        # O ncurses pode mandar um mesmo redesenho em várias escritas no pty.
        self.pump(0.15, parar_quando_ocioso=True)
        return self.tela_png.save_screen_png(
            self.screen, self.out_dir / name, title=f"Barbearia do Sono - {name}"
        )

    def cut_sequences(self) -> list[list[Any]]:
        # A sequência do corte aparece como "A S D ...": teclas separadas por um espaço.
        sequencias = []
        for y in range(self.screen.lines):
            row = self.screen.buffer[y]
            texto = "".join((row[x].data or " ")[0] for x in range(self.screen.columns))
            for m in re.finditer(r"(?<!\S)[ASD](?: [ASD])+(?!\S)", texto):
                sequencias.append([row[x] for x in range(m.start(), m.end(), 2)])
        return sequencias

    def next_cut_key(self) -> str | None:
        # Só a próxima tecla do corte é sublinhada, inclusive no painel Tab.
        sequencias = self.cut_sequences()
        for teclas in sequencias:
            for cell in teclas:
                if cell.underscore and not cell.reverse:
                    return cell.data.lower()
        # Terminal sem sublinhado: a primeira tecla visível ainda sem reverso.
        for teclas in sequencias:
            for cell in teclas:
                if not cell.reverse:
                    return cell.data.lower()
        return None

    def auto_cut(self, duration: float) -> None:
        deadline = time.monotonic() + duration
        while time.monotonic() < deadline:
            self.pump(0.12)
            text = self.screen_text()
            if "FIM DO DIA" in text or "BARBEARIA FECHADA" in text:
                break
            key = self.next_cut_key()
            if key:
                self.send(key)

    def expect(self, text: str, timeout: float) -> bool:
        deadline = time.monotonic() + timeout
        self.pump(0.0)
        if text in self.screen_text():
            return True
        while time.monotonic() < deadline:
            self.pump(0.05)
            if text in self.screen_text():
                return True
            if self.proc.poll() is not None and self.eof:
                break
        return text in self.screen_text()

    def expect_any(self, options: list[str], timeout: float) -> bool:
        deadline = time.monotonic() + timeout
        self.pump(0.0)
        text = self.screen_text()
        if any(opt in text for opt in options):
            return True
        while time.monotonic() < deadline:
            self.pump(0.05)
            text = self.screen_text()
            if any(opt in text for opt in options):
                return True
            if self.proc.poll() is not None and self.eof:
                break
        text = self.screen_text()
        return any(opt in text for opt in options)

    def expect_not(self, text: str, duration: float) -> bool:
        deadline = time.monotonic() + duration
        self.pump(0.0)
        if text in self.screen_text():
            return False
        while time.monotonic() < deadline:
            self.pump(0.05)
            if text in self.screen_text():
                return False
        return text not in self.screen_text()

    def dump_failure(self, msg: str) -> None:
        print(f"[jogar.py] FALHA: {msg}", file=sys.stderr)
        print("--- tela atual ---", file=sys.stderr)
        print(self.screen_text(), file=sys.stderr)
        print("------------------", file=sys.stderr)
        try:
            self.snap("falha")
            self.png("falha")
        except Exception:
            pass

    def run_script(self, lines: Any) -> int:
        for lineno, raw in enumerate(lines, 1):
            line = raw.strip()
            if not line or line.startswith("#"):
                continue
            cmd, _, arg = line.partition(" ")
            arg = arg.strip()

            try:
                if cmd == "wait":
                    self.pump(float(arg))
                elif cmd == "key":
                    self.send(KEY_MAP.get(arg.upper(), arg))
                    self.pump(0.05)
                elif cmd == "type":
                    self.send(arg)
                    self.pump(0.05)
                elif cmd == "snap":
                    if not arg:
                        raise ValueError("snap requer NOME")
                    self.snap(arg)
                elif cmd == "png":
                    if not arg:
                        raise ValueError("png requer NOME")
                    self.png(arg)
                elif cmd == "auto":
                    self.auto_cut(float(arg))
                elif cmd == "expect":
                    text, timeout = parse_text_and_number(arg)
                    if not self.expect(text, timeout):
                        self.dump_failure(
                            f"linha {lineno}: texto {text!r} não apareceu em {timeout:.1f}s"
                        )
                        return 1
                elif cmd == "expect_re":
                    pattern, timeout = parse_text_and_number(arg)
                    rx = re.compile(pattern)
                    deadline = time.monotonic() + timeout
                    self.pump(0.0)
                    while not rx.search(self.screen_text()) and time.monotonic() < deadline:
                        self.pump(0.05)
                    if not rx.search(self.screen_text()):
                        self.dump_failure(
                            f"linha {lineno}: padrão {pattern!r} não apareceu em {timeout:.1f}s"
                        )
                        return 1
                elif cmd == "expect_any":
                    raw_opts, timeout = parse_text_and_number(arg)
                    options = [o.strip() for o in raw_opts.split("||") if o.strip()]
                    if not options:
                        raise ValueError("expect_any requer ao menos uma opção")
                    if not self.expect_any(options, timeout):
                        self.dump_failure(
                            f"linha {lineno}: nenhum de {options!r} apareceu em {timeout:.1f}s"
                        )
                        return 1
                elif cmd == "expect_not":
                    text, duration = parse_text_and_number(arg)
                    if not self.expect_not(text, duration):
                        self.dump_failure(
                            f"linha {lineno}: texto proibido {text!r} apareceu na tela"
                        )
                        return 1
                else:
                    raise ValueError(f"comando desconhecido: {cmd!r}")
            except Exception as exc:
                print(f"[jogar.py] erro na linha {lineno}: {exc}", file=sys.stderr)
                return 1
        return 0

    def close(self) -> None:
        # Dá chance de o processo encerrar limpo (ex.: após 'key Q' no menu).
        # Os roteiros terminam com Q no menu: se o jogo não sair sozinho em 3 s,
        # é travamento (por exemplo, join que nunca volta) e o teste falha.
        deadline = time.monotonic() + 3.0
        while self.proc.poll() is None and time.monotonic() < deadline:
            self.pump(0.05)
        self.saiu_sozinho = self.proc.poll() is not None

        # Se ainda está rodando (ex.: após falha de expect), tenta sair via 'q'
        # para evitar que o handler de SIGTERM do ncurses corra com a thread de desenho.
        if self.proc.poll() is None:
            for _ in range(2):
                if self.proc.poll() is not None:
                    break
                self.send("q")
                deadline = time.monotonic() + 1.0
                while self.proc.poll() is None and time.monotonic() < deadline:
                    self.pump(0.05)

        if self.proc.poll() is None:
            try:
                os.killpg(self.proc.pid, signal.SIGKILL)
            except (ProcessLookupError, PermissionError):
                try:
                    self.proc.kill()
                except ProcessLookupError:
                    pass
            try:
                self.proc.wait(timeout=2.0)
            except subprocess.TimeoutExpired:
                pass

        try:
            os.close(self.fd)
        except OSError:
            pass


def main(argv: list[str]) -> int:
    if len(argv) < 3:
        print(f"uso: {argv[0]} BINARIO DIR_SAIDA [ARGS_JOGO...]", file=sys.stderr)
        return 2

    driver = Driver(argv[1], argv[2], argv[3:])
    rc = 1
    try:
        rc = driver.run_script(sys.stdin)
    finally:
        if rc == 0:
            driver.pump(0.0)
            tela = driver.screen_text()
        driver.close()
    if rc != 0:
        return rc
    if not driver.saiu_sozinho:
        print("[jogar.py] FALHA: o jogo não terminou sozinho após o Q final (travou?)",
              file=sys.stderr)
        print(tela, file=sys.stderr)
        return 1
    if driver.proc.returncode != 0:
        print(f"[jogar.py] FALHA: o jogo saiu com código {driver.proc.returncode}",
              file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))

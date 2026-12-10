"""Pierwszy, tylko odczytowy most między działającym EU5 a NVDA.

Ten moduł działa wyłącznie, gdy fokus systemowy należy do eu5.exe. Odczyt
wykonuje istniejący prototyp poza procesem gry; skrypt nie wysyła wejścia do EU5.
"""

import datetime
import json
import os
import subprocess
import threading

import api
import appModuleHandler
import ui
import wx


EXPECTED = (
    "single_player_button",
    "settings_button",
    "exit_button",
)


def describe_menu(report):
    """Zwróć tekst tylko przy kompletnym, znanym kontekście menu."""
    if not report.get("Complete"):
        return "Nie udało się potwierdzić odczytu menu EU5."
    context = report.get("MenuWindowContext") or {}
    buttons = report.get("MenuButtons") or {}
    windows = report.get("WindowLayerStates") or {}
    if not (context.get("Usable") and buttons.get("Usable") and windows.get("Usable")):
        return "Odczyt menu lub okien jest niepełny."
    if context.get("Classification") != "known_windows_menu_signature" or not context.get("ButtonsPresented"):
        if context.get("Classification") == "known_window_open_signature":
            return "Otwarte okno zasłania menu. Nie przedstawiono przycisków menu."
        return "Stan menu jest nieustalony. Nie przedstawiono przycisków."
    found = []
    for name in EXPECTED:
        matches = [item for item in buttons.get("Buttons", []) if item.get("Name") == name]
        if len(matches) != 1:
            return "Nie udało się jednoznacznie odczytać trzech przycisków menu."
        texts = [value.strip() for value in matches[0].get("DescendantTexts", [])
                 if isinstance(value, str) and value.strip()]
        if len(texts) != 1:
            return "Brakuje jednoznacznej etykiety przycisku menu."
        found.append(texts[0])
    return ("Z pamięci EU5 odczytano: " + ", ".join(found)
            + ". Widoczność i aktywność przycisków nieustalone.")


def probe_path():
    configured = os.environ.get("EU5_ACCESS_PROBE")
    if configured:
        return configured
    return os.path.join(os.path.expanduser("~"), "Documents", "Codex", "EU5 Access",
                        "build", "EU5AccessProbe-v063.exe")


class AppModule(appModuleHandler.AppModule):
    __gestures = {
        "kb:NVDA+shift+f8": "readMenu",
        "kb:NVDA+shift+f9": "repeatLast",
    }

    def __init__(self, *args, **kwargs):
        super().__init__(*args, **kwargs)
        self._busy = False
        self._last_message = "Nie ma jeszcze wyniku odczytu menu."

    def _game_has_focus(self):
        foreground = api.getForegroundObject()
        module = getattr(foreground, "appModule", None)
        return getattr(module, "appName", "") == "eu5"

    def _finish(self, message):
        self._busy = False
        self._last_message = message
        if self._game_has_focus():
            ui.message(message)

    def _read_worker(self, executable):
        report_dir = os.path.join(os.path.dirname(executable), "reports")
        stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S-%f")
        report_path = os.path.join(report_dir, stamp + "-nvda-menu.json")
        try:
            os.makedirs(report_dir, exist_ok=True)
            result = subprocess.run(
                [executable, "--menu-buttons", report_path],
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
                timeout=190,
                creationflags=subprocess.CREATE_NO_WINDOW,
                check=False,
            )
            if not os.path.isfile(report_path):
                message = "Nie zapisano raportu odczytu menu EU5. Kod: {}.".format(result.returncode)
            else:
                with open(report_path, "r", encoding="utf-8") as stream:
                    message = describe_menu(json.load(stream))
                message += " Raport: {}.".format(os.path.basename(report_path))
        except subprocess.TimeoutExpired:
            message = "Odczyt menu EU5 przekroczył limit czasu."
        except (OSError, ValueError, KeyError, TypeError):
            message = "Nie udało się odczytać raportu menu EU5."
        wx.CallAfter(self._finish, message)

    def script_readMenu(self, gesture):
        if self._busy:
            ui.message("Odczyt menu EU5 nadal trwa.")
            return
        executable = probe_path()
        if not os.path.isfile(executable):
            ui.message("Nie znaleziono programu EU5 Access. Sprawdź jego ścieżkę.")
            return
        self._busy = True
        ui.message("Odczytuję menu EU5. Może to potrwać kilkadziesiąt sekund.")
        threading.Thread(target=self._read_worker, args=(executable,), daemon=True).start()

    def script_repeatLast(self, gesture):
        ui.message(self._last_message)

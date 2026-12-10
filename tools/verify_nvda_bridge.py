"""Wąskie sprawdzenie prezentacji na dwóch zapisanych raportach EU5."""

import importlib.util
import json
import pathlib
import sys
import types


root = pathlib.Path(__file__).resolve().parents[1]
for name in ("api", "ui", "wx"):
    sys.modules[name] = types.ModuleType(name)
app = types.ModuleType("appModuleHandler")
app.AppModule = object
sys.modules["appModuleHandler"] = app
spec = importlib.util.spec_from_file_location("eu5_nvda_bridge", root / "nvda-addon" / "appModules" / "eu5.py")
bridge = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bridge)


def report(name):
    with (root / "build" / "reports" / name).open(encoding="utf-8") as stream:
        return json.load(stream)


menu = bridge.describe_menu(report("20260927-200441-344-menu-buttons.json"))
assert all(label in menu for label in ("Nowa gra", "Ustawienia", "Wyjdź")), menu
assert "nieustalone" in menu, menu
open_settings = bridge.describe_menu(report("20260927-195825-291-menu-buttons.json"))
assert "Nie przedstawiono" in open_settings, open_settings
assert "Nowa gra" not in open_settings, open_settings
assert "Nie udało" in bridge.describe_menu({"Complete": False})
print("Most NVDA: 3 sprawdzenia na raportach zapisanych i wyniku niepełnym zaliczone.")

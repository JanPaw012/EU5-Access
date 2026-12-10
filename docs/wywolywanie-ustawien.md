# Wywoływanie Ustawień z menu głównego — badanie odczytowe

Stan na 28 września 2026. Badano zainstalowane pliki `C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V` oraz wcześniej zapisane raporty. Bieżący `binaries\eu5.exe` ma SHA-256 `c0db888da5e132cd6ab50c2c531c7cae419488bea0054cf8ac348616332683ef`, zgodny z raportami prototypu. Zasób PE podaje `FileVersion=1.0`; nie traktujemy go jako potwierdzenia wersji wydania gry. Nie uruchamiano EU5 ani nie zmieniano jej plików.

## Potwierdzona ścieżka w definicji GUI

- `game/main_menu/gui/frontend_mainview.gui:770–779` definiuje `button_wax` o nazwie `settings_button`, tekście `SETTINGS` i bloku `action_tooltip` z `on_action = "[FrontEndMainView.OnSettings]"`. W tej definicji nie ma osobnego `onclick`, `shortcut`, `focuspolicy`, `enabled` ani `visible` przy samym przycisku. Nie określono też `click_type` lub `click_mode` dla jego `action_tooltip`.
- `game/main_menu/gui/shared/main_menu_buttons.gui:1647–1652` definiuje `button_wax` jako typ `button` z szablonami wyglądu i wspólnych właściwości. `game/loading_screen/gui/shared/defaults.gui:44–49` opisuje te wspólne właściwości; nie zawierają przypisania klawisza ani metody `OnSettings`. `game/main_menu/gui/shared/frontend_templates.gui:25–28` nadaje `FrontEndBottomSectionButton` rozmiar i zasadę układu, bez obsługi klawiszy.
- Rodzic `mainmenu_panel` w `frontend_mainview.gui:385–391` ma warunek `enabled = "[Or(Not(FrontEndMainView.HasUnviewedLegalDocuments), FrontEndMainView.IsShowingInitialLanguageSelection)]"` i `visible_at_creation = no`. Sama obecność `settings_button` w podłączonym drzewie nie dowodzi więc, że można go w danej chwili aktywować. Wartość `visible_at_creation` dotyczy utworzenia, nie bieżącej widoczności.
- `game/main_menu/gui/settings/setting_types.gui:803–819` definiuje typ okna `jomini_settings_window` i jego nagłówek `SETTINGS`. Nie znaleziono w badanych plikach GUI ciała metody `FrontEndMainView.OnSettings`; sama deklaracja akcji nie ujawnia implementacji silnika.

Przycisk w działającej grze był wcześniej odczytany jako `settings_button` z tekstem „Ustawienia” w raporcie `build/reports/20260927-200441-344-menu-buttons.json`; użytkownik potwierdził samo menu i odczyt nazwy przez NVDA. W odrębnych, potwierdzonych stanach `jomini_settings_window` miało u32 `+0xD8 = 0x00004018` przy menu oraz `0x00004000` przy otwartych Ustawieniach. Jest to użyteczna sygnatura potwierdzenia wyniku w tej wersji, nie uniwersalny bit widoczności. Sam raport przycisku nie rejestruje naciśnięcia ani metody aktywacji.

## Droga klawiaturowa: nadal niepotwierdzona

W plikach `*.shortcuts` pod `game` i `jomini` nie znaleziono przypisania otwierającego Ustawienia głównego menu. `game/loading_screen/gui/shortcuts.shortcuts` zawiera `confirm = ""` i `close_window = ""` jako puste miejsca na skróty silnika, co **nie** przesądza, jak silnik obsługuje Enter. `jomini/loading_screen/gui/map_editor/mapeditor.shortcuts` zawiera `settings = ""`, lecz dotyczy edytora mapy, nie tego menu. Definicje `settings_button` i jego szablonów nie określają kolejności Tab ani zachowania Entera.

Z tego materiału wynika, **jaką akcję logiczną przypisano przyciskowi** — `FrontEndMainView.OnSettings` — ale nie wynika bezpieczny sposób wywołania jej przez zewnętrzny prototyp. Nie ma dowodu, że wysłanie Entera do okna EU5 aktywuje wybrany w liście NVDA `settings_button`. Prototyp 0.6.2 nadal używa Entera wyłącznie do otwarcia szczegółów wyniku; nie wysyła akcji do gry.

**Korekta po uwadze użytkownika z 28 września 2026:** nie opieramy obsługi na natywnym Tab/Enter EU5. Kierunek to [osobna warstwa dostępności przekazująca odczyt gry do NVDA](integracja-nvda.md). Samo wywołanie `FrontEndMainView.OnSettings` pozostaje nierozwiązane; wersja 0.6.3 nadal nie aktywuje gry.

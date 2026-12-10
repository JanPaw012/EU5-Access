# Jeden odczyt menu i warstwy okien — wersja 0.6.2

Ctrl+F8 używa jednego pełnego skanu obiektów GUI, po czym odczytuje `windows_layer`, gałąź `mainmenu_panel` i ponownie `windows_layer`. Program wymaga tych samych adresów, nazw, klas, rodziców i u32 +0xD8 okien w obu wąskich odczytach. Odczyt listy przycisków zachowuje sprawdzenie pełnych tablic dzieci i tekstów potomków. Jeśli którykolwiek etap jest niepełny albo stan okien zmieni się między odczytami, raport jest niepełny i lista przycisków nie pojawia się w wynikach. Jest to jeden skan i jedna migawka raportu, ale nie atomowa migawka całego silnika.

Reguła prezentacji jest zachowawcza. Gdy `jomini_settings_window` i `achievements_window` mają dokładnie wartości wcześniej zaobserwowane przy potwierdzonym menu (`0x00004018` i `0x00024018`), prototyp pokazuje **strukturalną listę** przycisków wraz z komunikatem, że widoczność, aktywność, fokus i inne nakładki nadal są nieustalone. Gdy któreś okno ma dokładnie wartość zaobserwowaną po jego otwarciu (`0x00004000` albo `0x00024000`), przyciski pozostają zapisane diagnostycznie w JSON, ale nie są przedstawiane w liście NVDA jako bieżące menu. Inna wartość albo brak jednego z okien również wstrzymuje listę. W obszarze „Przyciski menu — diagnostyka” pozostaje jeden wpis wyjaśniający decyzję, a obszar „Stany okien — diagnostyka” pokazuje odczytane okna.

Wzorce pochodzą z potwierdzonych prób 27 września 2026 dla SHA-256 EXE `c0db888da5e132cd6ab50c2c531c7cae419488bea0054cf8ac348616332683ef`: [Ustawienia i warstwa okien](warstwa-okien-d8.md), [Osiągnięcia](osiagniecia-d8.md), [lista przycisków](przyciski-menu.md). Para [menu → Ustawienia](stany-przyciskow-menu.md) wykazała, że pola samych trzech badanych przycisków i ich rodziców nie zmieniły się; dlatego nie są używane do filtrowania. Dopasowanie dwóch znanych wartości okien nie rozpoznaje innych dialogów, modalności, zasłonięcia ani aktywności. Enter nadal otwiera tylko szczegóły w prototypie; nie aktywuje EU5.

## Wynik próby przy otwartych Ustawieniach

Źródło sprawdzone lokalnie: `build/reports/20260927-195825-291-menu-buttons.json` z 27 września 2026. Użytkownik przekazał, że w chwili Ctrl+F8 Ustawienia były otwarte i lista przycisków nie została przedstawiona; podany komunikat brzmiał „Połączono odczyty menu i 9 okien. Sygnatura po otwarciu okna: Ustawienia. Nie przedstawiono 42 przycisków jako bieżącego menu”. Potwierdzenie ekranu i odbioru komunikatu pochodzi od użytkownika, a szczegóły strukturalne z raportu.

Raport 0.6.2 ma `Complete=true`, `MenuButtons.Usable=true`, `WindowLayerStates.Usable=true` i `MenuWindowContext.Usable=true`. Jeden pełny skan odczytał 7102,7 MiB bez błędów bloków i ponownie odczytał 4825/4825 obiektów. Gałąź menu miała 180 węzłów i 42 przyciski, a warstwa okien dziewięć okien. Obie ścieżki wskazują ten sam adres `mainmenu_panel`; odczyty okien przed i po gałęzi menu były zgodne. PID 17436, czas startu procesu, baza modułu i SHA-256 zgadzają się z wcześniejszą sesją A/B.

`jomini_settings_window` miało u32 +0xD8 `0x00004000`, czyli dokładną sygnaturę wcześniej potwierdzonego otwarcia; `achievements_window` miało `0x00024018`, zgodną z wcześniejszym menu. Kontekst raportu to `known_window_open_signature`, `ButtonsPresented=false`. W wynikach jest jeden wpis „Lista przycisków nieprzedstawiona” i **zero** wpisów przycisków, choć strukturalne 42 obiekty zachowano w JSON do diagnostyki. Wstrzymanie listy zadziałało w tej jednej, potwierdzonej sytuacji. Nie potwierdza to zachowania przy innych oknach, nakładkach ani ponownego pokazania listy po zamknięciu Ustawień.

W tym etapie analizowano zapisany raport i zmieniono tylko dokumentację. Nie uruchamiano nowego testu technicznego, gry ani nie zmieniano instalacji lub konfiguracji.

## Wynik próby przy samym menu

Źródło sprawdzone lokalnie: `build/reports/20260927-200441-344-menu-buttons.json` z 27 września 2026. Użytkownik potwierdził samo menu główne w chwili Ctrl+F8 i przekazał, że NVDA odczytało trzy wskazane przyciski: „Nowa gra”, „Ustawienia” i „Wyjdź”. To niezależna ocena odczytu przez użytkownika; raport techniczny ustala strukturę i wartości okien.

Raport 0.6.2 ma `Complete=true`, `MenuButtons.Usable=true`, `WindowLayerStates.Usable=true` oraz `MenuWindowContext.Usable=true`. Skan odczytał 7102,7 MiB bez nieudanych bloków i ponownie odczytał 4825/4825 kandydatów. Odczytał 180 węzłów gałęzi menu, 42 przyciski i dziewięć okien; `ButtonsPresented=true`, `Classification=known_windows_menu_signature`. W obszarze przycisków zapisano 42 wpisy oraz wpis objaśniający kontekst. Trzy sprawdzone etykiety są pod tymi samymi nazwami i numerami strukturalnymi co wcześniej: #10 `single_player_button` — „Nowa gra”, #20 `settings_button` — „Ustawienia”, #22 `exit_button` — „Wyjdź”. `jomini_settings_window` ma u32 +0xD8 `0x00004018`, a `achievements_window` `0x00024018` — dokładne wartości wcześniejszych prób przy menu.

Raporty przy otwartych Ustawieniach i przy samym menu mają ten sam PID 17436, czas startu procesu, bazę modułu, SHA-256, adres `mainmenu_panel` i tożsamości dziewięciu bezpośrednich okien. Między nimi tylko `jomini_settings_window` zmieniło u32 +0xD8 z `0x00004000` na `0x00004018`; pozostałych osiem wartości nie zmieniło się. Podczas pierwszej próby lista 42 przycisków została wstrzymana, a podczas drugiej przedstawiona i trzy nazwy odczytane przez NVDA. To potwierdza działanie obu gałęzi prezentacji w tych dwóch stanach tej sesji. Nie dowodzi pełnej widoczności, braku innych nakładek, aktywności ani możliwości wywołania przycisku Enterem.

Analizowano tylko zapisane raporty i zaktualizowano dokumentację. Bez zmian kodu, kompilacji, nowych testów technicznych, uruchamiania gry przez asystenta lub zmiany instalacji.

## Historyczna instrukcja prób

Próbę Ctrl+F8 przy potwierdzonych otwartych Ustawieniach wykonano; wynik opisano wyżej. Nie trzeba jej powtarzać ani wykonywać nowej pary A/B. W obszarze „Przyciski menu — diagnostyka” pozostał komunikat o wstrzymaniu listy, bez pozycji przycisków.

Osobną próbę Ctrl+F8 przy potwierdzonym samym menu również wykonano; wynik i ocenę NVDA opisano wyżej. Nie trzeba ponawiać obu stanów ani pomiaru A/B.

## Walidacja i granice

Wersję 0.6.2 zbudowano bez ostrzeżeń jako `build/EU5AccessProbe-v062.exe`; zachowano 0.6.1. Jeden zakończony przebieg zestawu technicznego zaliczył 145 sprawdzeń (`build/reports/self-test-v062.json`). Nowe przypadki obejmują pokazanie listy przy dwóch znanych sygnaturach menu, wstrzymanie przy otwartych Ustawieniach i przy nieznanej wartości oraz odrzucenie zmiany okna podczas odczytu gałęzi menu. Testy użyły danych syntetycznych i pamięci własnego procesu. Późniejsze próby na EU5 w obu potwierdzonych stanach opisano wyżej. Asystent nie uruchamiał gry ani nie zmieniał instalacji lub konfiguracji.

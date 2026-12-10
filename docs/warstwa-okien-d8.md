# Jednorazowy odczyt okien `windows_layer` — 0.5.9

Ten dokument opisuje historyczny samodzielny pomiar. Wersja 0.6.2 używa jego dwóch potwierdzonych sygnatur w [połączonym odczycie menu i okien](menu-i-okna.md); obecny launcher wskazuje 0.6.2.

## Cel i pochodzenie wzorców

Wersja 0.5.9 odczytuje całe u32 przy `+0xD8` każdego bezpośredniego dziecka klasy `CPdxGuiWindow` w jednej podłączonej `windows_layer`. Obejmuje wszystkie takie okna w tej warstwie, nie tylko Ustawienia i Osiągnięcia. Wzorce porównawcze pochodzą z potwierdzonych przez użytkownika sekwencji menu → okno → menu w raportach z 27 września 2026, PID 17436. Są powiązane wyłącznie z EXE o SHA-256 `c0db888da5e132cd6ab50c2c531c7cae419488bea0054cf8ac348616332683ef`.

| Nazwa okna | Wartość podczas potwierdzonego menu | Wartość podczas potwierdzonego otwarcia |
| --- | --- | --- |
| `jomini_settings_window` | `0x00004018` | `0x00004000` |
| `achievements_window` | `0x00024018` | `0x00024000` |

Raport oznacza tylko dokładne dopasowania dla tych dwóch nazw jako „wartość zgodna z pomiarem przy menu” albo „wartość zgodna z pomiarem po otwarciu tego okna”. Każda inna nazwa lub wartość otrzymuje „stan nieustalony”. Nawet dopasowanie nie stanowi rozpoznania widoczności, zasłonięcia, modalności, fokusu ani możliwości aktywacji.

## Wynik pojedynczej próby 0.5.9

Źródło: `build/reports/20260927-185914-573-window-layer-states.json` z 27 września 2026. Użytkownik potwierdził przez OCR/Viewpoint samo menu główne bez otwartego okna. Raport ma `Complete=true`, a migawka `WindowLayerStates.Usable=true`. Obejmuje dziewięć z dziewięciu bezpośrednich okien `windows_layer`; dla każdego wartość była zgodna w dwóch odczytach. PID 17436, czas startu procesu, baza modułu i SHA-256 zgadzają się z wcześniejszymi potwierdzonymi seriami Ustawień i Osiągnięć. Skan odczytał 7102,6 MiB bez nieudanych bloków i 4825/4825 obiektów ponownie odczytał; kalibracja licznika dzieci +0x104 pozostała jednoznaczna na 96 rodzinach.

| Okno | u32 +0xD8 | Wynik porównania |
| --- | --- | --- |
| `create_container` | `0x61F06018` | Stan nieustalony |
| `create_social_profile_window` | `0x00006018` | Stan nieustalony |
| `legal_docs_viewer` | `0x00024018` | Stan nieustalony |
| `login_window` | `0xFF106018` | Stan nieustalony |
| `jomini_settings_popup` | `0x00004018` | Stan nieustalony |
| `jomini_settings_window` | `0x00004018` | Zgodne z wcześniejszym pomiarem przy menu |
| `mainmenu_load_window` | `0x00004000` | Stan nieustalony |
| `achievements_window` | `0x00024018` | Zgodne z wcześniejszym pomiarem przy menu |
| `JominiServerBrowser` | `0x00006018` | Stan nieustalony |

Niskie bity `+0xD8` w `mainmenu_load_window` wynoszą `0x00`, mimo potwierdzonego samego menu na ekranie. To pokazuje, że wzorca `0x18` / `0x00` nie wolno automatycznie uogólniać na wszystkie nazwy okien. Różne okna mają też identyczne pełne słowa przy `+0xD8`, więc sama wartość nie identyfikuje okna ani jego widoczności. Raport nadal nie potwierdza zasłonięcia, modalności, fokusu, aktywności lub dostępności menu przez NVDA.

Jedną dodatkową migawkę przy otwartych Ustawieniach wykonano; wynik poniżej. Nie trzeba wykonywać dodatkowej fazy po ich zamknięciu, bo odwracalność tego okna została wcześniej zmierzona.

## Porównanie menu → Ustawienia w tej samej sesji

Źródła: raport menu `20260927-185914-573-window-layer-states.json` i raport otwartych Ustawień `20260927-190454-448-window-layer-states.json`, oba w `build/reports/`, z 27 września 2026. Użytkownik niezależnie potwierdził przez OCR/Viewpoint odpowiednio samo menu i otwarte Ustawienia. Oba raporty 0.5.9 mają `Complete=true`, `WindowLayerStates.Usable=true`, dziewięć okien, ten sam PID 17436, czas startu, bazę modułu, SHA-256 i adres `windows_layer`. Adresy wszystkich dziewięciu obiektów również się zgadzają. W B skan ponownie odczytał 4825/4825 kandydatów bez nieudanych bloków.

| Okno | Menu | Ustawienia |
| --- | --- | --- |
| `jomini_settings_window` | `0x00004018` | `0x00004000` |
| `achievements_window` | `0x00024018` | `0x00024018` |
| `mainmenu_load_window` | `0x00004000` | `0x00004000` |
| Pozostałe sześć okien bezpośrednich | Wartości z tabeli wyżej | Bez zmian |

Spośród dziewięciu okien zmieniło się tylko `jomini_settings_window`, z tym samym pełnym słowem i pod tym samym adresem co w starszej, niezależnie potwierdzonej serii Ustawień A/B/C. Osiem innych okien stanowi stabilne kontrole w tym przejściu, ale ich niezmienność nie dowodzi, że są ukryte. Dane wzmacniają rozpoznawanie **stanu okna Ustawień o tej nazwie** w tym EXE; nie wyjaśniają znaczenia poszczególnych bitów ani zasłonięcia, modalności, fokusu lub aktywności.

## Obsługa pomiaru

W historycznej próbie launcher wskazywał 0.5.9, a tytuł okna zawierał „EU5 Access 0.5.9”. Przy niezależnie potwierdzonym menu użytkownik nacisnął **Ctrl+F9** albo przycisk „Stany okien”. Narzędzie nie otwiera gry ani jej okien; wykonuje jedną migawkę. Nie trzeba ponawiać tej serii.

Po pomiarze fokus wraca do pola „Stan odczytu”. Oczekiwany komunikat zaczyna się od „Odczytano u32 +0xD8 dla … okien bezpośrednio pod windows_layer”, podaje liczby dopasowań i wartości nieustalonych, a na końcu nazwę raportu z końcówką `-window-layer-states.json`. Ctrl+Tab pozwala przejść do obszaru „Stany okien — diagnostyka”; strzałki przeglądają okna, Enter otwiera szczegóły, Escape wraca do listy. Jeśli raport jest niepełny, przekaż jego nazwę i komunikat — brakujące okna nie są wtedy traktowane jako zamknięte.

## Granice pomiaru

Pomiar wymaga ponownego potwierdzenia relacji rodzic–dziecko i licznika dzieci `+0x104`, jednego `mainmenu_panel` prowadzącego do `_root_` oraz jednoznacznej `windows_layer`. Wersja 0.5.9 sprawdza pełne listy bezpośrednich dzieci `_root_`, `_layer_`, `mainmenu_panel` i `windows_layer`, lecz nie przechodzi pozostałych rozbudowanych poddrzew. Sprawdza tożsamość i nazwy bezpośrednich okien oraz dwa zgodne odczyty ich `+0xD8` w odstępie co najmniej 300 ms. Rozbieżność odrzuca cały zestaw stanów. Migawka nie jest atomowa; nie bada innych warstw, nakładek ani innych procesów. Raport nie przechowuje surowych bloków pamięci. Skan korzysta z istniejących limitów 60 s, 16 GiB i 100 000 kandydatów; wybór ścieżki ma limit 30 s i 15 000 odczytów, a dodatkowy odczyt okien 15 s i 300 wywołań. Program nie wysyła klawiszy ani kliknięć do EU5, nie zmienia instalacji ani konfiguracji.

Ten etap był diagnostyczny. Wersja 0.6.2 wykorzystuje tylko dokładne, potwierdzone sygnatury do zachowawczego wstrzymania listy przy znanym otwartym oknie; nadal nie używa ich do nawigacji ani aktywacji przycisków gry.

## Wynik pierwszej próby 0.5.8 i przyczyna poprawki

Źródło: `build/reports/20260927-185018-960-window-layer-states.json` z 27 września 2026. Użytkownik niezależnie potwierdził, że podczas Ctrl+F9 widoczne było samo menu główne. Raport 0.5.8 ma `Complete=false`: skan odczytał 7102,7 MiB bez nieudanych bloków i ponownie odczytał 4825/4825 kandydatów, lecz pełne przejście drzewa zatrzymało się na limicie 3500 węzłów; zapisano 312 odrzuceń. Fragment drzewa zawierał jedno `mainmenu_panel`, a `windows_layer` miała dziewięć bezpośrednich okien z potwierdzoną listą dzieci. Program nie wywołał jeszcze pomiaru `+0xD8`: brak migawki `WindowLayerStates` i wpisów `window_layer_d8_diagnostic`. Nie wolno wyprowadzać z tego raportu stanu żadnego okna.

Wersja 0.5.9 ogranicza przejście do ścieżki potrzebnej do tego pomiaru. Zbudowano ją bez ostrzeżeń; jeden przebieg testów technicznych zaliczył 136 sprawdzeń, obejmując akceptację poprawnej lokalnej ścieżki mimo niepowiązanego obiektu oraz odrzucenie niespójnego licznika dzieci. Wynik próby 0.5.9 na EU5 opisano wyżej.

# Odpowiedniki API Civ V Access w EU5 — 30 września 2026

## Wynik i zakres

EU5 ma rzeczywiste odpowiedniki części mechanizmów używanych przez Civ V Access: nazwane kontrolki, wyszukiwanie potomka, odczyt silnikowego stanu widoczności, akcje przypisane do modeli danych i zdarzenia pokazania/ukrycia. Są to bindingi języka GUI oraz wewnętrzne funkcje natywnego silnika. Nie ustalono publicznego API DLL pozwalającego po prostu zarejestrować własny handler, odpowiednika `ContextPtr:SetUpdate` ani kompletnej drogi sprawdzenia aktywności przycisku i wykonania jego akcji na właściwym wątku.

Badanie było statyczne i odczytowe. Nie uruchomiono EU5, nie wywołano jej metod, nie dodano hooków ani aktywacji. Ponownie odczytany EXE: `C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe`, 142 660 216 B, FileVersion 1.0, SHA-256 `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`. RVA w tym dokumencie dotyczą tylko tego EXE; adres wykonania to baza modułu plus RVA. Nie są adresami obiektów między sesjami.

Źródłem porównania jest lokalnie odczytany kod Civ-V-Access z commitu `b76b16d94be95875c7e2e3eb3d8ff47e292ca5d5`, w tym `CivVAccess_BaseMenuItems.lua`, `CivVAccess_BaseMenuInstall.lua` i `CivVAccess_TickPump.lua`. Ten ostatni faktycznie instaluje `ctx:SetUpdate(TickPump.tick)`, a jego `runOnce` i subskrypcje są własną kolejką projektu, nie osobnym API gry. [Poprzednia analiza i linki do źródeł](civ-v-access-czas-interfejsu-20260930.md).

## Porównanie

| Mechanizm Civ V | Ustalenie w EU5 | Przydatność i ograniczenie |
| --- | --- | --- |
| `Controls[controlName]` | `PdxGuiWidget.AccessParent.FindChild('nazwa')`, rzeczywiście używane przez GUI, oraz korzenie kontekstów z wcześniej ustaloną tablicą. | Umożliwia odkrywanie konkretnego poddrzewa. Nasza szybka ścieżka już stosuje wąskie, odczytowe przejście po dzieciach, bez wywoływania funkcji gry. |
| `IsHidden()` | Zarejestrowane `PdxGuiWidget.IsVisible`, powiązane z natywną funkcją czytającą bit 3 bajtu `+0xD8`; stan propaguje się do potomków. | Znacznie mocniejszy dowód znaczenia pola niż korelacja samych wartości. Nie dowodzi zasłonięcia, fokusu ani możliwości kliknięcia. |
| `IsDisabled()` | Warunki `enabled` na rodzicu, przycisku i jego `action_tooltip`; kod widgetu/buttonu odrzuca część zdarzeń przy `+0xD8 & 2`. Odrębny binding `IsEnabled` prowadzi do wirtualnego predykatu. | Odpowiednik jest częściowo ustalony. Nie utożsamiamy znalezionego `IsEnabled` innego obiektu z pełnym stanem konkretnego przycisku; właściciel i wszystkie warunki akcji wymagają dalszego powiązania. |
| `SetShowHideHandler` | Stany GUI `_show`/`_hide` i `on_start`/`on_finish`; natywna propagacja widoczności wysyła zdarzenia 9/10 przez dispatcher z listami odbiorców. | Jest podstawa dla reakcji na zmianę UI. Nie ustalono bezpiecznej rejestracji naszego odbiorcy, jego usuwania ani wątku. Nie modyfikowano list odbiorców. |
| `ContextPtr:SetUpdate` | W badanych GUI menu/testera nie znaleziono deklaracji `on_update` ani potwierdzonej rejestracji własnego callbacku klatki. Dokładnego napisu `SetUpdate` nie znalazł też ograniczony przegląd EXE. | Nie potwierdzono bezpośredniego odpowiednika API Civ. To nie dowód braku wewnętrznej pętli aktualizacji EU5. Zdarzenia widoczności nie zastępują całego ticka. |
| Zdarzenia gotowości ładowania | `IsGamePreloading` i `IsGamePreloadingComplete` mają wcześniej wyśledzone implementacje i konkretny model `MainMenu`. GUI po ukończeniu ładowania czeka jeszcze 5 s przed ukryciem rodzica. | Można odróżniać gotowość modelu od zaniku paska. Nie znaleziono tu gotowej subskrypcji analogicznej do `Events.SequenceGameInitComplete`. |
| Semantyczne `OptionsClick()` i callbacki kontrolek | `FrontEndMainView.OnSettings` ma rejestrację i implementację; `ToolDialogButton.OnClick` prowadzi do callbacku przypisanego do modelu przycisku dialogu. | Potencjalna droga aktywacji bez współrzędnych. Same adresy funkcji nie wystarczają: potrzebne są właściwy obiekt, ABI, wątek i kontrola stanu. Enter nadal nie aktywuje. |

## Nowe dowody: nazwane kontrolki

`main_menu/gui/multiplayer_frontend.gui:149–150` rzeczywiście wywołuje `PdxGuiWidget.AccessParent.FindChild('server_id')`. `main_menu/gui/mods_gui/mods_gui.gui:230–231` łączy znalezionego potomka z `.IsVisible` i `.Hide`. To użycie mechanizmu przez samą grę, a nie tylko odnaleziony napis.

Łańcuch `FindChild`: string RVA `0x6568040` → rejestracja `0x3C3B70` → wrapper `0x31042E0` → metoda `0x30E80C0` → wyszukiwanie `0x8D9A20`. Metoda dzieli nazwę według `.`; dalszy kod przegląda dzieci `+0xF8/+0x104`, porównuje nazwy `+0x198` i schodzi rekurencyjnie. Potwierdza to znaczenie pól używanych już przez własne wąskie odczyty.

Wywołanie tej funkcji gry nie jest bezkosztowym odczytem: przygotowuje pojemnik fragmentów nazwy i go zwalnia. Z worker thread nie należy go wywoływać bez ustalenia reguł życia i współbieżności GUI. Odwzorowanie ograniczonego przejścia drzewa odczytami pamięci nadal jest obecnie bezpieczniejszą implementacją naszej listy. Nazwy, rodzice i etykiety wymagają ponownej walidacji; `FindChild` nie dowodzi widoczności.

## Nowe dowody: widoczność i cykl życia

Rejestracja `IsVisible` w `0x3C43B0` wskazuje wrapper `0x3104600`, który dla przekazanego obiektu wywołuje `0x6B2D50`. Ta funkcja zwraca dokładnie `!((byte[this+0xD8] >> 3) & 1)`. Nie czyta alpha ani tekstu. `SetVisible` z rejestracji `0x41170` prowadzi przez `0x7910A0` i `0x6B2D40` do `0x30DCEA0`, gdzie bit 4 oznacza lokalne ukrycie, a rodzice wpływają na bit 3. To nie jest wniosek wyłącznie z sąsiedztwa krótkich funkcji: wrapper `IsVisible` jawnie wywołuje ten getter.

`0x3102E50` propaguje efektywne ukrycie do dzieci. Przy zmianie bitu 3 tworzy zdarzenie 9 dla pokazania lub 10 dla ukrycia, przekazuje je do `0x31337A0`, a następnie iteruje po potomkach. Dispatcher przechodzi przez listy odbiorców kontekstu `+0x290` i widgetu `+0x138` i wywołuje ich funkcję wirtualną. Zidentyfikowano istniejącą obsługę zdarzeń; nie wyprowadzono sposobu dodania własnego odbiorcy ani wszystkich stanów animacji.

`loading_screen/gui/shared/sounds.gui:148–155` używa `_show`/`_hide` z `on_start` do dźwięków okien. Są to deklaracje stanów w zasobach gry, a nie automatycznie dostępna funkcja rejestracji callbacku dla naszej DLL.

Nie zmieniono na tej podstawie konserwatywnego klasyfikatora menu. Dalszy mały pomiar powinien porównać getter/bit 3 dla testera, jego przycisku, menu i okien modalnych podczas pokazania oraz ukrycia, z niezależnym obrazem. Silnikowe „visible” może być prawdziwe także dla kontrolki zasłoniętej innym oknem lub mającej zerową alpha podczas przejścia.

## Nowe dowody: ładowanie i akcje

`main_menu/gui/shared/frontend_templates.gui:355–423` definiuje `FrontendPreloadingWidget`. Dla aktywnej fazy używa `IsGamePreloading`; dla ukończonej `IsGamePreloadingComplete`. W stanie `_show` drugiego kontenera ma `duration = 5` i `on_finish = "[PdxGuiWidget.AccessParent.Hide]"`. To wyjaśnia, dlaczego logiczne ukończenie poprzedza zanik paska o około pięć sekund, obserwowany we wcześniejszych pomiarach. Nie stanowi nowego pomiaru czasu ani gwarancji zachowania wszystkich ekranów ładowania. [Wcześniej ustalone implementacje predykatów](konteksty-gui-eu5-20260930.md).

`FrontEndMainView.OnSettings`: string `0x632A408` → rejestracja `0x12EA30` → wrapper `0xF09770`, przechowujący wskaźnik metody `0xEFC520`. Implementacja operuje obiektami widoków z modelu (`+0x70/+0x78/+0x80`) i wywołuje ich metody wirtualne. Sprawdza też bit 3 widgetu jednego z widoków. To konkretna akcja modelu frontendu, nie metoda dowolnego obiektu `settings_button`.

`ToolDialogButton.OnClick`: GUI testera używa bindingu w `loading_screen/gui/applicationutils/tools_gui_dialogs.gui:98`; rejestracja `0x3C83A0` wskazuje wrapper `0x3106740`. Ten odczytuje `this+0x48` i wywołuje callback przez jego vtable `+0x10`, jeśli istnieje. Nie ustalono jeszcze drogi od rzeczywistego GUI buttonu do tego modelu i jego callbacku w działającej sesji. Wywołanie samego wrappera wymaga kontekstu systemu bindingów, nie tylko pointera GUI.

Warunki menu potwierdzają potrzebę walidacji akcji: `frontend_mainview.gui:388` warunkuje cały panel, a np. `continue_button` ma własne warunki i dodatkowe `onclick` przed `action_tooltip.on_action`. Wywołanie jednego `OnContinue` pomijające sekwencję mogłoby dać inne zachowanie niż przycisk. Dlatego znalezienie metod nie usuwa potrzeby potwierdzania przejść i nie daje automatycznej poprawnej aktywacji całego UI.

`IsEnabled` z rejestracji `0x3D4E90` wskazuje wrapper `0x330CA10`, thunk `0xDA91A4`, następnie slot vtable `+0x68`. `SetEnabled` tego samego zakresu prowadzi do slotu `+0x80`. Nie przypisano tych slotów do `CPdxGuiWidget`: obecna tablica widgetu ma inne znaczenie tych pozycji. Wniosek jest częściowy; wymagany jest właściwy model akcji i stan rodziców. Bit `+0xD8 & 2` w obsłudze zdarzeń jest mocną wskazówką flagi wyłączenia, ale nie kompletnym warunkiem aktywacji.

## Materiały własne i następny krok

Przegląd wykonano własnymi narzędziami `tools/survey_gui_api.py` i `tools/survey_gui_flags.py`, używając lokalnego Capstone. Ghidra nie była potrzebna w tym etapie; nie przypisujemy jej tych wyników. Każde uruchomienie narzędzi sprawdza dokładny hash EXE. Kod analizy nie uruchamia funkcji gry. Wnioski i ograniczenia pochodzą z odczytanych zasobów GUI oraz zweryfikowanych odwołań w kodzie; sama zbieżność napisów nie była dowodem implementacji.

Raporty: `build/reports/gui-api-refs-20260930.json`, `gui-api-widget-refs-20260930.json`, `gui-api-methods-20260930.txt`, `gui-api-implementations-20260930.txt`, `gui-api-widget-methods-20260930.txt`, `gui-api-final-targets-20260930.txt` i `gui-api-enabled-thunk-20260930.txt`. To ograniczone, własne raporty analizy, nie kopie EXE ani zasobów gry. Nie znaleziono ani nie wdrożono uniwersalnego API aktywacji dostępnego dla dodatku.

Jeden następny krok: przygotować odczytową sondę pól używanych przez `IsVisible` dla testera i menu podczas pokazania/ukrycia, bez modyfikowania flag, hooków lub list odbiorców, do osobnej próby z obrazem. Pozwoli to ocenić zamianę sygnatur ekranu na lepiej wyjaśniony odczyt bieżącego stanu; sam odczyt pól nie potwierdzi wykonania callbacków zdarzeń. Korzenie i wąskie odczyty już skracają odkrywanie; znalezione metody same nie znoszą obecnego 15-sekundowego opóźnienia proxy ani szerokiego skanu awaryjnego. Każdy start EU5 przez asystenta nadal wymaga jednorazowej zgody terminalowej, bez reguły prefiksowej.

## Wycofanie OCR i paneli — osobna zmiana wdrożona w tym etapie

Na polecenie użytkownika usunięto integrację OCR i wszystkie trzy pozycje paneli z rdzenia oraz domyślnego `build-inprocess.ps1 -SelfTest`. Dawne pliki eksperymentu pozostają źródłem historycznym, ale nie są kompilowane ani ładowane przez zwykłą DLL. Usunięto też zbędne linkowanie GDI. Pauza `Ctrl+Shift+F12` dla ręcznego OCR NVDA pozostaje.

Lista ma do 15 pozycji: 10 przycisków, 3 pozycje konta i 2 informacje. Podczas potwierdzonego ładowania może mieć 16. Niepotwierdzone informacje lub blok konta nadal są pomijane. Home/End i strzałki pozostają bez aktywacji. Zachowano 20-bitową normalizację flag oraz dotychczasowe warunki rozpoznania menu, testera i ładowania.

Jeden przebieg `build-inprocess.ps1 -SelfTest`: 7 eksportów i rzeczywiste wywołania systemowego VERSION API, 502 sprawdzenia nawigacji/kontekstu, 14 korzeni — PASS. Oddzielny odczyt finalnej DLL potwierdził brak napisów WinRT OCR/obrazowania i etykiet paneli oraz brak importu GDI; [raport](../build/reports/ocr-withdrawal-20260930.json). To sprawdzenia techniczne, bez EU5 i odsłuchu NVDA.

Użytkownik potwierdził zamknięcie EU5; skrypt aktualizacji ponownie sprawdził brak procesu, hash EXE i komplet czterech własnych plików. Wymieniono wyłącznie rdzeń: SHA-256 `6EFC5ECC4D197903FB5439303261DEC10C8689C208CB0244F67A038937684220`. Kopia poprzedniego rdzenia i manifestu: `build/inprocess-backups/20260930-233118-067/`. Nowej gry nie uruchomiono. Przy następnym własnym starcie użytkownik może sprawdzić End (suma kontrolna), następnie Góra (wersja, Zaloguj się, Stwórz konto, stan konta); na liście nie powinno być paneli ani „Wynik OCR”. Nowa wersja nie jest jeszcze potwierdzona odsłuchowo.

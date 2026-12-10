# Stan OK, warstwy GUI i kontrolowana aktywacja — 1 października 2026

## Zakres i pochodzenie

Badanie dotyczy tego samego zweryfikowanego EXE EU5: `C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe`, 142 660 216 B, FileVersion 1.0, SHA-256 `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`. Odczyt hasha ponowiono przy Ghidrze, kontroli instalacji i launcherze. Steam app 3450310, build 24187685; obraz menu z obu prób pokazuje 1.3.11(Pavia). RVA dotyczą tylko tego EXE. Adresów obiektów nie przenosić między procesami.

Wcześniejszy [pomiar Cancel i wątku](cancel-ok-i-watek-ghidra-20261001.md) oraz [powiązanie modelu](model-ok-testera-20261001.md) pozostają podstawą tożsamości. Nowe dwa przebiegi są odczytowe, bez wywoływania funkcji gry. Dopiero opisany niżej kod dodaje pierwszą kontrolowaną akcję; samo pomyślne zbudowanie nie dowodzi działania w EU5 ani odsłuchu NVDA.

## Rzeczywista analiza Ghidry

Użyto Ghidry 12.1.4, własnego `Eu5TargetDecompiler.java` i istniejącego projektu `%TEMP%\eu5-ghidra-static\EU5Static`, z kontrolą hasha, ograniczonymi funkcjami i cofnięciem transakcji. Nie importowano gry do workspace. Wszystkie wybrane dekompilacje zakończyły się `complete=true`. Nazwy funkcji w raportach są etykietami analityka, nie symbolami gry; częściowe typy dekompilatora sprawdzano z instrukcjami x64.

Raporty własne w `build/reports/`:

- `tool-dialog-ghidra-context-20261001.txt`: dodawanie/usuwanie okien priorytetowych, hover/fokus, lokalna pozycja i test punktu.
- `tool-dialog-ghidra-picking-20261001.txt`: kolejność warstw w `0x3134BA0`, picker `0x30DE7A0`, konwersja screen→local `0x30DC420`, fallback i potomkowie. Zakres funkcji fallback w pdata jest fragmentem; dekompilator objął dalsze bloki, nie traktować 0x27 jako pełnej długości funkcji.
- `tool-dialog-ghidra-alpha-20261001.txt`: getter, inicjalizacja i propagacja alpha, materialne testy punktu przycisku i okna.
- `tool-dialog-ghidra-activation-20261001.txt`: local rect→screen `0x30DC670`, stan widgetu `0x31B3440` i filtr zdarzeń przycisku `0x32921B0`.

Getter `0x6E3130` mnoży **float +0x110 i +0x114**. Konstruktor nadaje 1/1, a settery `0x30E17E0/0x30E1880` propagują produkt do dzieci. Powiązanie rejestracji GetAlpha prowadzi do wrappera `0x77C630` i tego gettera. Inne GetAlpha z wrapperem `0x2DC9DC0` czyta bool innego obiektu; nie stosować go do widgetu. `raw_E8` jest fragmentem wskaźnika, nie alpha. Wcześniejsze `0x31BE5B0` jest przejściem układu dzieci, nie potwierdzonym pełnym predykatem renderowania.

Widoczność `0x6B2D50` oznacza brak propagowanego bitu 3 w `+0xD8`; lokalny bit 4 wpływa na propagację. Bit 1 blokuje zdarzenia. Filtr `0x32921B0` dla zdarzenia 2 sprawdza `+0x8E8/+0x8EC/+0x8F8` i dwadzieścia liczników akcji. To silnikowe znaczenie pól, a nie tylko korelacja obrazu. Samo to nadal nie dowodzi braku zasłonięcia.

Picker `0x30DE7A0` sprawdza ukrycie, wirtualny test punktu `vtable+0x58`, stan widgetu/animacji, odwrotną kolejność dzieci, przezroczystość i maskę warstwy `+0x154`. Test punktu `0x30EA0C0` uwzględnia rozmiar oraz materialny predykat `material.vtable+0x30`. Dla przycisku `0x32BDEC0` i okna `0x32C5D80` predykat może uwzględniać dodatkowy kształt. Nie jest to getter alpha.

`0x3134BA0` wybiera najpierw specjalny korzeń `context+0xE0`, następnie odwrotnie listy `+0x2F0/+0x2FC` i `+0x308/+0x314`, potem korzeń z listy `+0x2C0/+0x2CC` lub bazę `+0xD8`. Capture `+0x130` zmienia odbiorcę. Lista `+0x2D8/+0x2E4` występuje także przy kontroli fokusu; nie nazywać jej automatycznie listą modali. Rekordy popupów `+0x1C0/+0x1CC` i pozostałe niezerowe listy są konserwatywnie blokowane w pierwszej akcji. Nie opracowano ogólnego klasyfikatora wszystkich okien.

## Dwie odczytowe próby i próba odwrotna

Każdy start zatwierdzono osobno w terminalu, bez prefiksu. Nowa sonda `native/tool_dialog_state_probe.c` robi dwa zgodne, wąskie odczyty, ponownie wiąże model i kończy się po limicie lub rozpoznanym przejściu do menu. Nie czyta dawnych obiektów testera po utracie kontekstu. Ograniczona opcja `--menu-context` czyta świeżo rozpoznane menu przez najwyżej 5 s. Nie jest elementem zwykłej dostępności.

| Próba | Wynik |
| --- | --- |
| PID 32560, start 00:58:31.651 UTC / 02:58 lokalnie | 233 zgodne próbki, 0 odrzuconych, 5 zmian. Pierwsza wersja sondy miała 90 s i zakończyła się przed zamknięciem; `tester_gone=0` nie oznacza niepowodzenia zamknięcia. Osobny odczyt menu w tej samej sesji potwierdził odwrotny stan list. |
| PID 25052, start 01:13:00.301 UTC / 03:13 lokalnie | Poprawiona sonda z limitem 120 s zakończyła się po 65 687 ms: 128 próbek, 0 odrzuconych, 2 zmiany, `tester_gone=1 menu_recognized=1`. Zmierzyła także właściwe alpha i specjalny korzeń przed i po zamknięciu. |

Raporty: `tool-dialog-read-20261001-005831-803.txt`, `tool-dialog-menu-inverse-32560-20261001.txt`, `tool-dialog-read-20261001-011300-476.txt`. W obu sesjach model typu 1558, tekst OK, callback i właściciel wskazywały ten sam rzeczywisty przycisk i okno. Dla PID 25052 główne HWND `1D0D88`, wątek 38164.

W obu próbach: przycisk i sześciu przodków mają zgodny łańcuch rodzic/dziecko, wspólny kontekst, brak ukrycia/wyłączenia; pełna znormalizowana sekwencja flag to `4000,4020,4020,4020,24900,4120,4120`. W drugiej zmierzono wszystkie siedem par alpha **1/1**. Stan przycisku `8E8=0,8EC=0,8F8=1`; jedyny niezerowy licznik to `+0x31C=1`, pozostałe dziewiętnaście 0.

Tester był jedynym wpisem listy `+0x2F0`; po zamknięciu liczba wpisów spadła **1→0** w tym samym kontekście. Pozostałe listy i popupy były puste, focus/pending/capture/drag były zerowe. Specjalny `_tooltip_root_` miał flagi `4120`, brak materiału i jedno ukryte dziecko (`4018`); pozostałe potomki tooltipa także były ukryte. W PID 32560 zmiana fokusu Win32 na inne okno nie zmieniła tych pól GUI — osobna bramka Win32 jest konieczna.

Obraz niezależnie potwierdza widoczny, niezasłonięty tester z OK, a potem menu bez testera: dla PID 32560 klatki 030 i 098, dla PID 25052 klatki 033 (`01:13:33.823`) i 065 (`01:14:06.233`). Menu pokazuje checksum b08d. Logi rdzenia: utrata testera→menu odpowiednio 105 i 104 ms. Nie wystąpił pełny skan. Te przejścia były dotychczasowym zamknięciem gry, nie nowym Enterem.

Przechwyty zakończyły się same po 120 s: PID 32560 72 klatki/119 próbek; PID 25052 68 klatek/119 próbek. Oba tymczasowe procesy zniknęły. Przed wymianą DLL ponownie sprawdzono brak EU5. Nie przypisujemy logowi mowy fizycznego odsłuchu.

## Implementacja pierwszej akcji

`native/tester_activation.inc` obsługuje wyłącznie zmierzony polski tester, jego rzeczywiste OK i callback z pustym wnętrzem. Model jest odczytywany na nowo z własności listy na rodzicu, typu rekordu, tekstu, callbacku i właściciela. Nie wywoływać wrappera bindingu `0x3106740` na wskaźniku widgetu. Właściwe wywołanie x64: callback `0x311AB70`, `this=RCX`, bool w AL; statycznie prowadzi do `CloseGuiWindow` przy pustym wnętrzu. Poprzedni pomiar wykazał dla operacji zamknięcia wątek HWND.

Enter jest przechwytywany w warstwie dostępności. Worker przekazuje własną wiadomość, a `WH_GETMESSAGE` wykonuje operację na konkretnym wątku HWND. Nie ma natywnego Tab/Enter, SendInput ani kliknięcia. Żądanie jest jednorazowe, klawisz ważny <300 ms, dostarczenie <500 ms, ponowienie przytrzymanego Entera nie dodaje żądań. Pauza, zmiana generacji, korzeni, fokusu/stanu okna lub opóźnienie odrzucają żądanie. Hook nie jest globalnym hookiem zdarzeń gry i nie podmienia pamięci EXE.

Na tym wątku ponownie sprawdzane są tożsamość, pełny siedmioelementowy łańcuch, alpha, flagi, akcje, warstwy, capture/fokus/popupy i stan Win32. Ograniczone drzewo ma kontrolę kontekstu, rodziców, cykli i kodu predykatów w zweryfikowanym EXE. Silnikowe konwersje i picker badają **środek rzeczywistego prostokąta OK**, wyłącznie jako sprawdzenie zasłonięcia: specjalny korzeń nie może nic zwrócić, a okno musi wskazać dokładnie ten OK. Współrzędne nie są zgadywane ani użyte do aktywacji. Ostatnia walidacja poprzedza bezpośredni callback jego modelu.

SEH zabezpiecza natywne wywołania; błąd wyłącza dalszą aktywację w tej sesji. Wyjątek może wystąpić po częściowej zmianie UI — nie twierdzimy, że SEH cofa akcję. Moduł własnego rdzenia jest przypinany do końca procesu, aby zatrzymanie/unhook nie zwolniły kodu kończącego callbacku.

Wynik nie opiera się na samym AL: rdzeń czeka najwyżej 3 s na puste kontenery testera i dwa zgodne odczyty rozpoznanego menu. Dopiero wtedy dodaje do zapowiedzi menu: „Tester sprzętu zamknięty przyciskiem OK”. Brak potwierdzenia wstrzymuje aktywację; odrzucenie ma osobny komunikat. Menu Enterem pozostaje nieobsługiwane. OCR i trzy panele pozostają usunięte; proxy 2 s i pierwsze 60 s wąskich odczytów zachowane.

## Sprawdzenia przed próbą EU5

Jeden końcowy przebieg po ostatniej poprawce: 7 eksportów, proxy z własnym zastępczym rdzeniem po 2031 ms, **510** sprawdzeń nawigacji/kontekstu, **19** korzeni, **75** testów żądań i modelu. Własne ukryte okno potwierdziło rzeczywisty transport hooka na wątek docelowy, dokładnie jedno wykonanie przy dwóch wiadomościach i odrzucenie wygasłych/starych/zmodyfikowanych/pauzowanych żądań. Fokus i natywna akcja w tym teście są fixture; test nie dowodzi działania EU5. Test natywnego callee z PAGE_NOACCESS potwierdził przechwycenie wyjątku (`caught=1`). Raporty `tester-activation-selftest-20261001.txt` i `activation-seh-selftest-20261001.txt`.

Przygotowany Core SHA-256 `C9C6050DF8D52618D0B77A7D454470E1B05E37D9D026640D400E9E0676DD8172`. `Update-InProcessCore.ps1` sprawdza zamkniętą grę, EXE, cztery własne pliki, tworzy kopię rdzenia/manifestu i pozwala przywrócić Core przez `-CorePath`. Jednorazowy launcher `Start-EU5OkActivationTrial.ps1` przypina cztery hashe. Opcjonalny przechwyt kopiuje po zakończeniu tylko trzy własne logi danego PID: startup, menu-discovery i activation.

Przed pierwszą próbą nie było jeszcze potwierdzenia callbacku w EU5 ani odsłuchu NVDA. Inne języki/układy, aktywne tooltipy/overlay Steam i szersze stany GUI nadal nie są potwierdzone. Nie rozszerzać akceptowanych flag lub warstw na podstawie samego podobieństwa.

## Pierwszy Enter — wynik PID 41860

Przy zamkniętej EU5 wymieniono wyłącznie Core; kopia starego Core `85B9304F87EC09CA14A6CB9441575730FBD88DA21128B936D09F132F8AFC2D6E` i manifestu jest w `build/inprocess-backups/20261001-034835-956/`. Nowy Core i pozostałe trzy własne pliki ponownie przeszły przypięte kontrole launchera. Kontrola składni trzech zmienionych skryptów PASS. Bez testów po samych zmianach dokumentacji.

Po **nowej jednorazowej zgodzie terminalowej, bez prefix_rule**, launcher uruchomił EU5 o `2026-10-01T01:50:23.5200734Z` / **03:50:23 lokalnie**, PID 41860, creation FILETIME 134352930235200734. Użytkownik wykonał End i Enter na OK.

| Zdarzenie UTC | Potwierdzenie |
| --- | --- |
| 01:50:26.364 | Wejście Core po pauzie proxy 2000 ms. |
| 01:50:30.140 | Tester potwierdzony z jednego korzenia. |
| 01:50:31.357 | Nowy snapshot testera z dwóch korzeni po poprawnym unieważnieniu starego. |
| **01:50:35.660** | `callback_begin` i `callback_result result=1`, **jeden token=1**, wątek **42556**, zgodny z oczekiwanym wątkiem HWND. To pierwsze rzeczywiste wywołanie callbacku OK przez DLL. Model `485EBEE2E90`, callback `485EBEE2EE0`, widget `4854A07B400`, HWND `7A0EBE`. Wszystkie bramki i picker przeszły przed wywołaniem. |
| 01:50:35.720 / 35.825 | Rdzeń wykrył utratę testera i rozpoznał komplet menu. |
| **01:50:35.932** | `tester_gone_menu_recognized`: finalne potwierdzenie pustych dialogów i stabilnego menu **272 ms po callbacku**, po dwóch odczytach. |

Nie ma odrzucenia, wyjątku, drugiego callbacku ani pełnego skanu w logach tej próby. Nie twierdzimy, że rozdzielczość millisekundowa logu mierzy czas wykonania callbacku. Klatka **011** (`01:50:34.954–35.020`) pokazuje tester z niezasłoniętym OK, a **012** (`01:50:35.960–36.077`) menu bez testera. Obraz 3200×2000, wersja 1.3.11(Pavia), checksum b08d; dolny toast Codex jest poza OK.

**Osobna ocena słuchowa użytkownika:** „Tester zamknięty, potwierdzenie i strzałki działają”. Potwierdza zamknięcie po Enterze, usłyszane potwierdzenie i powrót nawigacji z NVDA w tej sesji. To więcej niż przyjęcie wywołania API mowy, ale nie pełna zgodność wszystkich stanów/klawiszy.

Źródła próby są w `build/reports/eu5-frames-41860-134352930235200734-20261001-015023-757/`: `frames.tsv`, klatki 011/012 i trzy własne logi `activation-41860.txt`, `menu-discovery-41860.txt`, `startup-41860.txt`. Wynik przechwytu: `build/reports/ok-activation-capture-20261001-015021-343.out.txt`. Ostateczną liczbę klatek i zniknięcie pomocnika zapisano w STATUS po zakończeniu 120 s.

Funkcja pozostaje zainstalowana. **Obsługa:** w testerze End lub Dół wybiera rzeczywiste OK, Enter uruchamia kontrolę i akcję. Oczekiwany komunikat „Tester sprzętu zamknięty przyciskiem OK”, potem rozpoznane menu; strzałka odczytuje jego pozycję. Inne menu Enterem nie są aktywowane. Wszystko działa w procesie EU5; przechwyt jest tylko zakończoną diagnostyką tej próby.

**Jeden następny krok:** powiązać przycisk Ustawienia z modelem `FrontEndMainView.OnSettings` i jego bramkami przed dodaniem aktywacji, z potwierdzeniem rozpoznanego okna ustawień. Nie przenosić automatycznie bramek OK do całego menu i nie uruchamiać EU5 bez nowej zgody.

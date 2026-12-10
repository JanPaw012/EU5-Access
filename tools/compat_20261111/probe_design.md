# Sonda DB67 — projekt i implementacja, 11 listopada 2026

Własna, samodzielna [compat_db67_probe.c](../../native/compat_db67_probe.c) odczytuje metadane już uruchomionej gry. Nie włącza `eu5access_inprocess.c`, nie wykonuje discovery przez skan pamięci, nie instaluje hooków i nie wywołuje kodu EU5. [Profil DB67](../../native/compat_db67_profile.h) należy do osobnej sondy; nie dopuszcza EXE do produkcyjnego Core. Bieżący projekt nie zmienia instalacji ani nie uruchamia gry.

## Dlaczego osobna sonda

Historyczna [public_button_caption_probe.c](../../native/public_button_caption_probe.c) używała czytnika C0DB, całego Core i `discover_gui_from_roots → gui_panel_snapshot → inspect_object`. W tej drodze każdy rozpoznany Textbox panelu był czytany pod dawnym `+3C8` przed wykazaniem publicznej roli. Komunikat `private_payloads_exported=0` oznaczał brak eksportu, nie pomiar braku prywatnych odczytów. Sama podmiana hasha i przesunięcie wszystkich offsetów o8 nie daje bezpiecznej sondy DB67.

Nowa sonda korzysta ze statycznie opisanych klas, korzeni i pól DB67. Wspólne pola CPdxGuiWidget pozostały na `D8/E0/F0/F8/100/104/198`; zmiana Textbox `3C8→3C0` i kandydata dedykowanego podpisu Button `908→900` nie jest regułą dla kontekstu ani wszystkich klas. Dokładne źródła RTTI/instrukcji/Ghidry i status runtime0 zapisuje header.

## Pochodzenie, wywołanie i limity

Interfejs: `EU5AccessCompatDB67Probe.exe PID CREATION menu|credits-open|credits-closed`. Nie przyjmuje adresu pamięci, RVA, callbacka ani dowolnego programu. PID i creation wymagają dziesiętnych liczb. Tryb opisuje oczekiwaną fazę pomiaru; **nie jest dowodem stanu i nie wykonuje przejścia**.

Przed odczytem GUI sprawdzane są:

- uchwyt `PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ | SYNCHRONIZE`, creation i żywotność;
- ścieżka procesu i modułu głównego, nazwa `eu5.exe`, rozmiar obrazu;
- pełny SHA256 pliku DB67 i 272090232 B;
- nagłówek PE załadowanego obrazu, architektura, timestamp i rozmiar;
- po odczycie — creation/żywotność, ponowny hash pliku, ponownie creation/żywotność.

Budżety wynoszą5s odczytu,50000 RPM,4MiB i4096 odczytów węzłów. Listy dzieci mają limit256, ścieżki16 poziomów, a porównywany zestaw świadków512 metadanych w jednym snapshotcie. Nie ma fallbacku do `VirtualQuery`/skanu sterty, dawnych adresów, starego profilu lub automatycznej próby innego offsetu.

## Dozwolony przebieg

1. Dokładna tablica `FB86328`,16 rekordów po16B. Tag obsadzenia+8 i padding sprawdzane; pointer nieobsadzonego slotu nigdy nie jest dereferencjonowany. Korzenie i konteksty muszą być unikalne i zgodne w ponownym odczycie.
2. Tylko bezpośrednie dzieci root, nazwane `_tools_dialog_` i `_layer_`, a następnie `mainmenu_panel`, `JominiFrontEndCreditsView`, `JominiCreditsWindow`. Nazwy czytane są jako potwierdzone pole PdxString: header16B i najwyżej63B technicznego identyfikatora, dwa zgodne odczyty i NUL. Nie czyta się64B sąsiedniego dictionary ani nie zgaduje inline po bajtach wskaźnika. Nieznane identyfikatory nie są wypisywane.
3. W menu wyłącznie ścieżki klas rozwinięte w [porównaniu GUI](../../build/reports/compat-gui-20261111.md). Nie odwiedza się wszystkich Textbox panelu. Nazwane przyciski ID0–9 identyfikują techniczne nazwy; ID6 wymaga pustej nazwy i dokładnej dolnej grupy przed Settings/Credits/Exit. Nieznana niepusta nazwa nie jest anonimowością. ID1/7/9 są wymagane; brak górnej pozycji opcjonalnej jest raportowany. Anonimowy wariant nadal wymaga pełnego, potwierdzonego otoczenia.
4. ID0 Kontynuuj: tylko metadane przycisku, bez podpisu/modelu/zapisu. ID1–9: dokładnie jedno dziecko Textbox, ten sam kontekst, odwrotna relacja parent/children i zgodność pointera+900. Dopiero potem odczyt16B nagłówka pola publicznego podpisu+3C0.
5. Twórcy: widok i dokument są osobnymi kotwicami. Brak dokumentu przed pierwszym otwarciem pozostaje brakiem, nie „ukrytym” stanem. Back wymaga pełnej ścieżki klas, `mainmenu_load`, zewnętrznego Button, wewnętrznego pustego `back_button` bez własnego podpisu oraz drugiego dziecka Textbox. Tożsamość wewnętrznego przycisku także trafia do porównania snapshotów.
6. Dwa kompletne odczyty i porównanie pól oraz rejestru. Osobny zestaw metadanych wszystkich odwiedzonych przodków wykrywa zmianę tożsamości/rodzica/kontekstu/stanu między odczytami. Odmowa zeruje cały wynik; raport odmowy nie publikuje częściowych ról.

Wypisywane są jedynie publiczne role, adresy/metadane powiązań, RVA typu, surowe flagi, liczby dzieci, obecność nagłówka i wskazówki jego formatu. Nagłówki nie są wypisywane bajt po bajcie. Dla heap nie jest dereferencjonowany pointer payloadu podpisu. Pola `tag/heap/length/capacity` są opisane jako **historical_layout_hint**, nie potwierdzony dekoder DB67. Jedyny odczytywany tekst stanowią techniczne nazwy widgetów potrzebne do identyfikacji; treść podpisów, dokumentu, konta i zapisu nie jest odczytywana.

Surowe D8, obecność obiektu, zgodny RTTI lub zachowany nagłówek nie potwierdzają aktywności ani możliwości działania. Wynik sukcesu nosi nazwę `metadata_observed`, a `phase_state_proven` pozostaje false. Sonda nie potwierdza modalności/pickera, callbacków, mowy ani ACK otwarcia/powrotu.

## Fixtures i budowa

[Build-EU5CompatProbe.ps1](../Build-EU5CompatProbe.ps1) kompiluje zwykłą sondę i wariant `EU5_COMPAT_SELFTEST` z `-Wall -Wextra -Werror`. Uruchamia wyłącznie syntetyczny wariant we własnym procesie. Sam nie uruchamia sondy na EU5 ani gry i nie instaluje plików.

Fixtures używają rzeczywistego RPM własnych obiektów, z osobnym mapowaniem znanego RVA tablicy. Zakazane zakresy obejmują prywatne Textbox konta/zapisu/dokumentu i heap payload publicznego podpisu. Sprawdzane są m.in. pusta/nieznana nazwa, duplicate anchor/child, obcy rodzic/kontekst/pointer podpisu, dodatkowe dziecko, własny podpis inner, wymiana inner między snapshotami, zmiana nagłówka, stale ptr w nieobsadzonym slocie, wadliwy tag/padding/storage/nazwa, limit RPM, optional menu, lazy document, odmienny hash i creation. Żaden fixture nie kontaktuje się z EU5 ani nie ustawia fokusu.

Receipt: `build/reports/compat-probe-build-20261111.json`, pola `ProbePath`, `ProbeHash`, `SelfTestExitCode`, `SelfTestLog`, `SelfTestLogHash`, `Sources=[{Path,Hash}]`, `ExpectedExeHash`, `BuildWerror=true`. Dokładne trzy źródła to sonda, profil oraz builder. Hashe sprawdzane są przed i po budowie. Artefakt główny: `build/EU5AccessCompatDB67Probe.exe`. Stały log odbioru: `build/reports/compat-probe-selftest-20261111.txt`; zachowany jest również log konkretnej próby budowy. Powtórna budowa nie nadpisze istniejącego udanego receipt.

## Granica następnego pomiaru

Potrzebny będzie osobno autoryzowany start DB67 i ręczne lub wcześniej potwierdzone dojście do menu. Stary Core0217 ma odmówić nowego EXE; sonda nie wymaga jego rezydencji i nie omija odmowy. Pierwsza sesja zbiera tylko menu i oba człony Twórców w zastanym stanie. Późniejsze `credits-open`/`credits-closed` są osobnymi odczytami tej samej sesji po rozpoznanym otwarciu/powrocie. Sonda sama nigdy nie wykonuje tych operacji. Wynik snapshotu nie zastępuje pomiaru poprawnego zdarzenia/ACK lub odbioru NVDA.
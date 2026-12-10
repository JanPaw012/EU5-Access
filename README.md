# EU5 Access

Dostępność Europa Universalis V dla użytkownika NVDA. Natywna DLL działa
wewnątrz procesu gry, odczytuje rzeczywisty interfejs bez OCR i wykonuje
zweryfikowane akcje na wątku gry. Nie wymaga stałego procesu pomocniczego.

## Bieżące wsparcie

Domyślną wersją językową gry jest **English**. Bieżący Core 3F6C
rozpoznaje angielskie i polskie podpisy na adaptacyjnej ścieżce
odczytu. Sonda na EXE 5427 odczytała dziewięć publicznych pozycji
angielskiego menu. Zakres potwierdzony w grze, stan prób NVDA i
działania dostępne dla poszczególnych kompilacji są w
[STATUS.md](STATUS.md).

## Dokumentacja

- [STATUS](STATUS.md): bieżąca wersja, potwierdzone działanie, ograniczenia i następny krok.
- [Adaptacyjny odczyt](docs/odczyt-adaptacyjny-20261210.md): aktualna ścieżka rozpoznawania interfejsu.
- [Indeks API](docs/api-index.md): modele, callbacki, warunki, kod i źródła pomiarów.
- [Uzgodnienia obsługi](docs/uzgodnienia-obslugi.md): klawiatura i zachowanie poszczególnych ekranów.
- [Katalog raportów](docs/README.md): dokumenty tematyczne i historia badań.
- [AGENTS](AGENTS.md): trwałe zasady pracy.
- [Licencje zależności](THIRD_PARTY_NOTICES.md).

## Obsługa

Góra i Dół przeglądają bieżącą listę. Home i End przechodzą do jej
krańców. W rozpoznanych panelach Tab i Shift+Tab zmieniają obszar.
Ctrl+Shift+F12 wstrzymuje i wznawia nawigację. Dostępność aktywacji
zależy od zweryfikowanego profilu EXE i stanu interfejsu.

## Kod i narzędzia

- [Punkt wejścia bieżącego Core](native/core_5d52_read_stage.c) i [wspólna implementacja](native/eu5access_inprocess.c).
- [Budowa bieżącego Core](tools/Build-EU5Core5D52Read.ps1) i [instalacja](tools/Install-EU5Core5D52Read.ps1). Te skrypty korzystają z lokalnej instalacji EU5, kompilatora i dowodów zgodności w `build/`. Czysty klon zawiera źródła. Pełna budowa i instalacja wymagają przygotowanego środowiska pomiarowego na Windows.
- Test parsera RTTI działa w czystym klonie. Z katalogu projektu wykonaj `python -B -m unittest discover -s tools -p 'test_derive_eu5_gui_types.py'`.
- Test katalogu GUI uruchamia się bez gry poleceniem `python -B -m unittest discover -s tools -p 'test_eu5_gui_catalog.py'`. Wymaga lokalnej kopii referencji CK3-access i zgodnego manifestu `build/reports/ck3-access-review-20261024/sources.json`.
- Lokalne raporty, manifest instalacji, kopie DLL i zależności binarne pozostają w `build/`. Odnośniki do tych ścieżek w dokumentacji wskazują materiały dostępne w środowisku roboczym.
- Dawny dodatek NVDA, host, obserwator oraz ich skrypty dokumentują wcześniejsze eksperymenty.

Każdy start EU5 przez asystenta wymaga nowej, jednorazowej zgody terminalowej
bez trwałej reguły prefiksowej. Zasady wymiany plików są w [AGENTS.md](AGENTS.md).

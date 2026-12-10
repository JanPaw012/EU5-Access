# Wspólna weryfikacja Zawartości — 4 października 2026

Użytkownik zapytał, czy można sprawdzać wpisy zwiniętych kategorii bez ręcznego potwierdzania każdej kategorii w każdym kraju. Instalację przygotowanej CoreC3F8 odłożono do zbadania wspólnych modeli i formatów. Badania wykonano w PID33080/creation134356174216733372 z Core2D27; samo pytanie użytkownika nie oznaczało zamknięcia gry. Późniejsze zamknięcie, instalacja164F i nowa próba są poniżej.

## Wynik i zakres

Nie trzeba powtarzać próby każdej nazwy w każdym kraju, aby sprawdzić obsługę wspólnego formatu. Walidacja źródła/modeli oraz testy parsera mogą obejmować całe listy i rodziny formatów. Próby NVDA pozostają potrzebne dla reprezentatywnych zachowań interfejsu i nowych odmów. Nie jest to deklaracja odczytania wszystkich ukrytych nazw ani pełnego sprawdzenia GUI wszystkich krajów.

Nowa odczytowa sonda `--content-models` potwierdziła wszystkie modele kategorii bieżącego kraju, niezależnie od rozwinięcia GUI. [Raport](../build/reports/content-model-catalogue-33080-20261004.txt): exactEXE, creation33080, source1714, selected fullrefCB, page3 i locale1. GameLobby+590 zawiera7 kategorii,6 niepustych i1 pustą; liczby Itemów66,2,21,47,0,15,8, łącznie159. Dwie kompletne uporządkowane próbki zgodne, exactVT i pełna referencja kraju, source/layout/locale przed i po, unikalność Itemów wewnątrz kategorii. Native0/payload0/publicNames0/scans0, exit0. Sonda nie czyta Item+10, nazw ani body tooltipów. Puste wektory Itemów są raportowane, a puste całe źródło kategorii odmawia. Werror i niezależny read-only review ACCEPT; poprzednią sondę zachowano jako `EU5AccessContentCategoriesProbe.C3F8-before-model-catalogue.exe`.

## Ghidra, instrukcje i szablony

Root wykonał dwie celowane dekompilacje zgodnego EXE w istniejącym projekcie TEMP, Ghidra12.1.4, bez pełnej autoanalizy i kopiowania gry do workspace:

- [GetName i switch](../build/reports/content-item-name-switch-ghidra-20261004.txt):1572AC0/15976A0;
- [15 bezpośrednich helperów](../build/reports/content-item-name-direct-helpers-ghidra-20261004.txt).

Ghidra oraz instrukcje potwierdzają, że GetName przekazuje Item+10 do wspólnego formattera. Nie potrzebuje on rozwiniętego widgetu kategorii. SignedBYTE Item+18 wybiera wariant, a aktywny wskaźnik wariantu nie jest PdxString. Przed skokiem brak bramki zakresu; tag−1 prowadzi do fatal. Nie wolno wywoływać formattera na podstawie samego RTTI Itema lub z niezweryfikowanym wariantem.

Ghidra zgłosiła truncation/normalization tablicy switch oraz odczyt niedostępnego adresu. Dlatego rzeczywiste22 DWORDy i granice kodu sprawdzono niezależnie w PE/instrukcjach. Dekompilatorowe `default` oznacza tagi2/5/15, nie ogólną obsługę nieznanych wartości. Dane tablicy za kodem nie są instrukcjami. [Pełny raport pochodzenia i pokrycia](../build/reports/publicname-family-coverage-20261004.md) zawiera .pdata, cele, RIP kluczy i dokładne linie szablonów PL/EN. GetConcept nie posłużył do zgadywania rodzin Name.

Piętnaście bezpośrednich helperów ma ten sam publiczny szablon `#TOOLTIP:FAMILY,$DESC_KEY$ $KEY_LOC|L$#!`. C3F8 obsługiwała dziewięć z tych rodzin. Dodano pozostałe sześć: LEVY_SETUP, ESTATE_PRIVILEGE, SITUATION, FORMABLE_COUNTRY, RELIGIOUS_ASPECT, OMEN. To dowód składni statycznych szablonów, nie żywego wyniku każdego Itema. Trzy ścieżki wirtualne, obejmujące siedem tagów, nadal wymagają powiązania konkretnych payloadów, VT i celów; same metadane źródła tego nie dowodzą.

Pełny odczyt nazw zwiniętych Itemów bezpośrednio z modeli wymagałby osobnego kontrolowanego mechanizmu na HWND, z typed payload/member/source/country/locale oraz ownership/cleanup. Takiego mechanizmu w tej poprawce nie dodano. Zwykła nawigacja nadal czyta świeże publiczne Name:Type rozwiniętych wpisów. Nie rozwijano grup ani nie zmieniano kraju automatycznie.

## Kod i testy

Zmiana produkcyjna wyłącznie w `native/map_country_public_text.inc`: sześć exactfamilies w istniejącej strict-key branch. Pozostają limit klucza96, pełne UTF-16, style/reset/depth, odmowa unknown/control/icon oraz dotychczasowe modele, callbacki i bramki. Nie pobiera się treści tooltipów ani nie aktywuje linków. Wcześniejsze dziewięć rodzin zmierzonych w Grec/Premiach/Prawosławiu pozostaje; [wcześniejszy raport](nieodczytane-nazwy-kategorii-20261004.md).

Dwa fixtures obejmują jawnie syntetyczne podstawienia sześciu statycznych szablonów: source/converted/nesting, invalidkeys, wrongcase/unknownfamily, missing/mixedreset i granicę96/97. Panel wykonuje rzeczywisty parser/visit/pair/path/freshcaption oraz odmowę po zmianie podpisu i izolację niedomkniętej pary bez gołego Type. Nie są to pomiary żywych nazw ani mapowania Type. Read-only sanity ACCEPT i root przegląd zakresu; jeden celowo dobrany przebieg po zmianie: PublicText1212 + Panel324 = **1536 PASS**, native0/private0. Core i ProductionProbe Werror. Nie powtarzano niezmienionych zakresów2D27. Raporty wcześniejszych1083 sprawdzeń zachowano w `build/reports/C3F8-before-common-name-coverage/`.

**Core164F**, SHA256 `164F1841C5C7D17F95A22BCD6F3C31B724C1D941AE0E99009B9C8F3C664C1F49`,831488B, zachowany `build/EU5AccessCore.164F-common-name-coverage.dll`, kopia hash zgodny. C3F8 też zachowana. SI_INPUT_ACTIONS_ENABLED=0, proxy2s/60s narrow, bez OCR/news/stałego pomocnika i Graj.

## Instalacja i nowa próba

Po odpowiedzi „Zamykam” pierwszy odczyt jeszcze widział33080; po15s drugi potwierdził zeroEU5. CheckOnly oraz właściwy updater zweryfikowały exactEXE/manifest4; updater ponowił zero tuż przed copy. Wymieniono wyłącznie Core. Kopia poprzedniej2D27+manifest `build/inprocess-backups/20261004-225741-105/`; świeżo zweryfikowano hash kopii2D27 i zgodność wszystkich4 aktualnych plików. Launcher przypięty164F, MapTrial CheckOnly PASS, bez startu.

Nowy launcher próby `tools/Start-EU5NamesTrial-20261004-2258.ps1` sprawdza pin164F i dotychczasowe pełne preflight, a atomic CreateNew-marker blokuje drugi start, także gdyby w UI zapisano regułę tego polecenia. Root poprosił o świeżą jednorazową terminalową zgodę `require_escalated`, bez `prefix_rule`. Po jej zatwierdzeniu request21:01:42.8254503UTC, start21:01:44.6405276UTC (23:01 Warszawa), PID31288/creation134356213046405276. Ścieżka procesu, manifest/hash Core oraz załadowane z instalacji Core/Proxy/Controller potwierdzone. Nie rozpoczęto kampanii i nie uruchomiono stałego procesu pomocniczego.

## Potwierdzenie użytkownika

4 października 2026 użytkownik zgłosił: „Wcześniej nie odczytywane nazwy są teraz odczytywane. Możesz zaktualizować dokumentację, a ja zamknę teraz grę.” Zapisujemy to jako potwierdzenie odsłuchu wcześniej odrzuconych nazw sprawdzonych w próbie31288/Core164F. Użytkownik nie wskazał kraju, kategorii ani poszczególnych nazw, więc nie przypisujemy tej odpowiedzi do pełnego47/47 katalogu Prawosławia lub każdej nowej rodziny. Poprzedni proof47/47 pozostaje odrębnym technicznym pomiarem C3F8.

Nie jest to potwierdzenie wszystkich6 dodatkowych statycznych formatów, każdego kraju, wszystkich ukrytych nazw, testera ani szybkości. Liczniki oraz rozwijanie/zwijanie były już potwierdzone w poprzedniej2D27. Nie powtarzamy udanej próby nazw tylko dla ponownego potwierdzenia. Po zapowiedzi zwykłego zamknięcia sesji niezależny odczyt potwierdził `EU5_PROCESS_COUNT=0`; sesja31288 zakończona. Core164F i kopia2D27 pozostają. Ta aktualizacja zmienia wyłącznie dokumentację, bez kompilacji, testów lub nowego uruchomienia.

## Jeden następny krok

Etap odczytu wcześniej brakujących nazw zakończony. Uzgodnić z użytkownikiem jeden kolejny element mapy do udostępnienia. Nie żądać prób każdej kategorii/kraju ani powtarzać działających nazw/liczników/rozwijania/zwijania. Trzy ścieżki wirtualne formattera oraz kontrolowany odczyt pełnych nazw zwiniętych modeli pozostają ograniczeniami, nie wdrożonymi funkcjami. Każdy ewentualny kolejny start asystenta nadal wymaga świeżej jednorazowej terminalowej zgody bez prefix.

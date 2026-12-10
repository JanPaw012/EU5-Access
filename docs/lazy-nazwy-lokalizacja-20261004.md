# Nazwy krajów po rozwinięciu grupy i tożsamość lokalizacji — 4 października 2026

Przygotowana zmiana zachowuje pełne źródło krajów, podział według potwierdzonej geografii i rzeczywiste liczniki. Podczas otwierania drzewa worker odczytuje źródło oraz geografię wszystkich krajów. Na HWND pobiera nazwy reprezentantów unikalnych podgrup, bez formatowania wszystkich nazw krajów. Dopiero świadome naciśnięcie Prawej na podgrupie przygotowuje nazwy jej wszystkich krajów. Liście pozostają niedostępne do nawigacji aż do ukończenia i ponownej walidacji całej podgrupy. Sam odczyt nazw nie otwiera listy, nie wybiera kraju i nie rozpoczyna kampanii.

## Wynik pierwszej próby Core7E3E

Root przygotował Core **7E3E7E11CF057FC0BC855359400DF5AB0AEE3AA2D5475F4F45EBBF84682E1995**, zachowany jako `build/EU5AccessCore.7E3E-overview-content-lazy-tree.dll`. Końcowe kompilacje Core, ProductionProbe i ContentProbe przeszły z Werror. Root zainstalował wyłącznie Core7E3E po świeżym zeroEU5/exactEXE/manifest4 i ponownym zero przed copy. Rollback5FC7+manifest `build/inprocess-backups/20261004-050030-049/` i launcher pin7E3E/CheckOnly zweryfikowane. Po świeżej jednorazowej zgodzie bez prefix wystartował PID21148/creation134355565163862133. Log wykazał pełne przygotowanie drzewa w **1109 ms i 8 partiach** dla źródła1714, wobec 40547 ms i 458 partii w poprzedniej sesji5FC7. Użytkownik potwierdził szybsze pojawienie drzewa. To porównanie dwóch sesji po zmianie strategii, a nie gwarancja czasu każdego startu ani przygotowania nazw każdej podgrupy.

Tryb GROUPS działa po świadomym otwarciu drzewa z potwierdzonej rzeczywistej listy. Bezpieczny preload przed gotowością mapy nadal nie ma dowodu pełnego world/source/GUI oraz właściwego kontekstu formatterów; nie został wdrożony. Geografia i liczniki obejmują całe aktualne źródło — w ostatniej sesji 1714 krajów — niezależnie od liczby już pobranych nazw. Nazwy krajów są odroczone do rozwinięcia podgrupy; żaden częściowy wynik nie zmniejsza licznika ani nie udostępnia pojedynczych liści. Dalsze poprawki liczników i kategorii zachowują tę strategię; szczegóły pierwszej próby są w [raporcie odmów](odmowy-licznikow-i-kategorii-20261004.md).

## Pochodzenie kontraktów

Zgodny EXE: `C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe`, SHA-256 `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`. Raporty własnych instrukcji PE są przypięte do tej sumy. Celowany batch Ghidry w istniejącym TEMP zakończył trzy funkcje: `357F4D0:13E`, `35817B0:13A` i `3741460:4C4`; raport `build/reports/locale-active-language-ghidra-20261004.txt`. Ustalenia ABI sprawdzono z instrukcjami, bez kopiowania plików gry do projektu.

Oddzielny pomiar roota w zakończonej sesji PID38524/creation134355497256777248 potwierdził odczyt metadanych: `known=1`, `version=1`, `transaction=4294967296`, `observer=1`, `native_calls=0`, `key_payload_exported=0`. Źródło: `build/reports/country-categories-items-locale-38524-20261004.txt`. Ten pomiar potwierdza reprezentację stempla w tej sesji, a nie szybkość ani ocenę nazw z NVDA.

## Aktywna lokalizacja

`CPdxLanguageSetting` (`VT6542418`, setter `36CDBE0`) przechowuje żądany wybór ustawienia. Nie służy jako dowód aktywnej lokalizacji. Zarejestrowane funkcje `GetLanguage` modeli rozgrywki też nie wskazują języka interfejsu.

Localizer `357C660` używa kontekstu transakcji przez `3583960`. Modułowy TLS przechowuje uchwyt w `+47A8` oraz bit inicjalizacji w `+4A28`. Wspólny uchwyt transakcji ma RVA `7620390`; jego niski DWORD wskazuje jeden z 16 managerów o stride `D0` od `75DEBC8`. Manager musi mieć `+C8=1`, rzeczywistą aktywną tabelę w `+80` oraz jednoznaczne członkostwo tej tabeli w ograniczonej tablicy języków `+88/+90/+94/+98`.

`35817B0` wybiera lub tworzy rzeczywistą tabelę języka i zapisuje `manager+80`; uwzględnia też nadpisanie parametrem `language`. Czytnik używa aktywnej tabeli, nie wybranego indeksu ustawienia. `SLanguageData` ma publiczny klucz języka jako PdxString16 przy `+0` oraz nagłówek słownika lokalizacji `+30/+38/+3C/+40/+48`. Stempel zachowuje tożsamość tabeli, członkostwo, klucz i metadane słownika. Klucza ani treści słownika nie eksportuje do logów.

## Licznik przeładowania

RTTI callbacku wskazuje `NNameUtils::GetCurrentLocalizationVersion`. Instrukcje getteru `4376590` i callbacku `43AB110` potwierdzają licznik DWORD pod RVA `75F57B8`. Inicjalizacja getteru jest chroniona przez `84661DC`, a istniejący observer rejestrowany przez `357E8C0`. Callback ma vtable `66908B8` i slot `+10=43AB110`, który zwiększa licznik. Czytnik nie wywołuje getteru ani nie zakłada, że niezarejestrowane zero jest poprawnym stemplowaniem.

Observer jest w mapie wskazywanej przez `83FF7B8`. Dokładny owner to adres licznika. Ograniczony lookup FNV-1a po ośmiu bajtach adresu wymaga tego ownera i właściwego callbacku; nie skanuje sterty ani całej mapy. Nagłówek mapy i znaleziony rekord są częścią stempla. Wymagane są brak aktywnego zapisu pod `8382904` oraz `83840C2=0`.

`357F060` wykonuje przeładowanie przez `357EA60`, a droga `357F0CC` powiadamia zarejestrowane observery. `357EA60` ponownie ustala aktywną tabelę i przebudowuje dane. Komenda `switchlanguage` (`2D8D590`, callback `2D8BF10→357F4D0`) jawnie obsługuje przeładowanie i zmianę języka podczas działania. Nie ma podstaw do założenia, że język zmienia się wyłącznie po restarcie. Licznik dotyczy ustalonej drogi powiadamiania po przeładowaniu; nie jest dowodem objęcia wszystkich hipotetycznych, nieudokumentowanych mutacji w miejscu. Dlatego pozostają dodatkowe bramki tożsamości tabeli, słownika, członkostwa i transakcji.

Najważniejsze raporty instrukcji: `locale-active-manager-instructions-20261004.txt`, `locale-language-table-instructions-20261004.txt`, `locale-version-registration-instructions-20261004.txt`, `locale-observer-map-instructions-20261004.txt`, `locale-active-notify-instructions-20261004.txt` i `locale-active-switch-commit-20261004.txt` w `build/reports`.

## API i odmowa

`native/map_country_locale.inc` udostępnia `MpCountryLocaleIdentity`, `mpc_locale_read`, `mpc_locale_current` i `mpc_locale_hwnd_current`. Worker wykonuje dwa zgodne odczyty wspólnego managera. Nie używa własnego TLS i nie wywołuje native getterów. Aktor dodatkowo wymaga swojego rzeczywistego HWND thread oraz równości jego istniejącej transakcji TLS ze wspólnym uchwytem. Nieznany, niegotowy lub odmienny kontekst oznacza odmowę, bez podstawienia ustawienia draft i bez inicjalizowania lokalizacji.

`request_mpc_read_indices` przekazuje do statycznego mailboxa wyłącznie kopie wartości: mode, indeksy, member/fullref, oczekiwaną pełną geografię, dokument, header i stempel lokalizacji. Tryb `MPC_READ_GROUPS` formatuje tylko nazwy grup, `MPC_READ_COUNTRIES` tylko nazwy krajów wskazanej podgrupy. Pozostają partie do 16, próg 25 ms, świeża kontrola source/member/geografii/fokusu/pauzy przed i po formatterach oraz cleanup istniejącej drogi nazw. Zmienione pole, serial, stempel lub częściowa odmowa nie publikuje liści.

`MpCountryUi.naming` pozwala workerowi czekać jak podczas budowy. Pauza, utrata fokusu, Tab/Shift+Tab i Escape przerywają prezentowanie wyniku; trwający mailbox pozostaje transport-owned do zakończenia. Oczekujące Enter/strzałki nie są kolejkowane ani odtwarzane. Udany commit zachowuje alokację drzewa, aktualną podgrupę, liczniki i rozwinięcia pozostałych grup. Przed zapowiedzią rozwinięcia następuje jeszcze wąska kontrola pozycji; jej odmowa używa dotychczasowej ograniczonej walidacji, bez fałszywego sukcesu.

Tab/Shift+Tab i Escape anulują odczyt nazw rozwijanej podgrupy także przy pending transportu. Początkowy building/GROUPS nie ma tego handoff: jego przygotowanie przerywają pauza lub utrata fokusu, a przechwytywanie nawigacji pozostaje wyłączone. Nie deklarować anulowania całego przygotowania drzewa tymi trzema klawiszami.

Przy zmianie lokalizacji zachowany cache nie staje się aktualny sam przez się. Odczyt i wybór są blokowane przez stempel; Tab/Shift+Tab, Escape i pauza pozostają dostępne. Nowe świadome otwarcie odczytuje świeży stempel i nazwy grup. Nie ma automatycznego ponawiania akcji ani pełnego preloadu nazw krajów.

## Końcowe sprawdzenia techniczne

Fixtures tree/catalogue/UI obejmują pustą nazwę pending przy pełnych licznikach, niedopuszczenie częściowych liści, atomowy commit pełnej podgrupy, zachowanie położenia i rozwinięć, nieciągłe indeksy, niezależność danych mailboxa od tablic wywołującego, osobne wywołania nazw grup/krajów, zmianę pełnego ref/geografii/lokalizacji, wynik z obcym serialem, odmowę oraz przerwanie oczekiwania bez replay. Starsze scenariusze wyboru i ograniczonego ponownego sprawdzenia używają jawnie przygotowanego syntetycznego cache; nowe lazy scenariusze zostawiają rzeczywiste początkowo puste nazwy.

Root zakończył celowany wspólny zakres: public431/panel198/overview162/overviewactor79/categorybinder459/categoryactor412/contenthelper155/workspace512/tree193/catalogue153/UI392/controller427/input2523/transport1476/mapactor33, łącznie **7605 PASS**. To techniczne fixtures z własnymi zastępnikami usług, bez próby NVDA i bez wywoływania callbacków EU5. Po naprawie błędu indeksu ścieżki w własnym binderze powtórzono tylko jego zmieniony zakres; nie ponawiano poprawnych testów.

Końcowy odczyt roota `build/reports/country-categories-focus-final-38524-20261004.txt` potwierdził `bootstrap=1`, `binding=1`, `fallback=1`, `actor_surface=1`, `back=1`, głębokość16 oraz `page_at9=1/page_at10=0`, przy `native_calls=0`, bez prywatnych payloadów i heap scan. To dowód bieżącego odczytowego proof w zakończonej sesji, nie wykonania nowej aktywacji kategorii z NVDA. Instalacja, launcher pin i CheckOnly są potwierdzone powyżej. Zysk szybkości i przydatność komunikatów wymagają późniejszego pomiaru i oceny użytkownika.

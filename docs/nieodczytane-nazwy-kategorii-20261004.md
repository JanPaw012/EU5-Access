# Nieodczytane nazwy wpisów Zawartości — 4 października 2026

**Uzupełnienie:** pytanie o zwinięte grupy doprowadziło do wspólnego modelproof i targeted Ghidry/helperów. [Aktualny raport](wspolna-weryfikacja-zawartosci-20261004.md) opisuje159 Itemów bez rozwijania,15 bezpośrednich formatów,6 dalszych rodzin i Core164F/1536PASS. Core164F zainstalowana z kopią2D27 po zakończeniu33080. W próbie31288 użytkownik 4 października potwierdził odczyt wcześniej nieczytanych nazw; następnie niezależnie potwierdzono zamknięcie gry, EU5_PROCESS_COUNT=0. To ocena sprawdzonych nazw, bez rozszerzania na wszystkie kraje lub6 statycznych rodzin. C3F8 i wyniki poniżej są wcześniejszym etapem.

Użytkownik w próbie Core2D27, PID33080/creation134356174216733372, potwierdził odczyt liczników Podsumowania oraz rozwijanie i zwijanie kategorii Zawartości. Część wpisów w różnych kategoriach nadal dawała odmowę odczytu. Szybkość nawigacji oraz odczyt testera nie otrzymały osobnej oceny w tej odpowiedzi.

## Pochodzenie pomiarów

Użytkownik kolejno rozwinął Grec, Premie krajowe i Prawosławie. Ograniczona sonda `EU5AccessContentCategoriesProbe --content-text-proof` nie wykonywała callbacków ani getterów gry. Sprawdzała bieżący proces/creation i zgodny EXE, podłączenie i modele Itemów, widoczny tekst Name oraz Type, a następnie te same dane w powtórnym odczycie. Nie pobierała body tooltipów, danych konta ani pełnego skanu pamięci. Raporty mają `native_calls=0`, `private_payloads=0`, `heap_scan=0`.

| Rozwinięta kategoria | Wynik metadanych i stabilności | Nieczytelne nazwy przed poprawką | Raport |
| --- | --- | --- | --- |
| Grec | 6/6 nagłówków, 2/2 dzieci, stable1 | 1/2 | [Grec](../build/reports/content-text-grec-33080-20261004.txt) |
| Premie krajowe | 6/6 nagłówków, 66/66 dzieci, stable1 | 20/66 | [Premie krajowe](../build/reports/content-text-national-bonuses-33080-20261004.txt) |
| Prawosławie | 6/6 nagłówków, 47/47 dzieci, stable1 | 3/47 | [Prawosławie](../build/reports/content-text-orthodoxy-33080-20261004.txt) |

W każdym odrzuconym wpisie Name miał `parsed=0/reason3/offset0`, a jego Type był poprawnie odczytany. To odmowa własnego parsera nieznanej rodziny znacznika, przy potwierdzonym bieżącym Itemie i niezmienionym tekście. Nie ma dowodu utraty powiązania tych wpisów z modelem. Początkowy raport `content-text-failures-33080-20261004.txt` z wszystkimi kategoriami zwiniętymi nie miał dzieci; jego exit9 oznaczał brak rozwiniętej kategorii wymaganej przez tę sondę, nie odmowę produkcyjnego nagłówka.

## Zakres poprawki

Dodano dokładnie dziewięć zmierzonych rodzin widocznego Name: `HEIRSELECTION`, `BUILDING_TYPE`, `DISASTER_TYPE`, `BUREAUCRACY_TYPE`, `CHARACTER_INTERACTION`, `SOCIETAL_VALUE`, `SUBJECT_TYPE`, `LAW`, `CABINET_ACTION`. W Grec odrzucano Sukcesję bizantyjską. Premie krajowe ujawniły siedem pierwszych rodzin; Prawosławie dodatkowo LAW i CABINET_ACTION oraz kolejny BUILDING_TYPE.

Wszystkie nowe rodziny korzystają z istniejącej ścisłej walidacji klucza. Limity długości, UTF-16, głębokość, kompletne resety, znane ikony i odmowa nieznanych rodzin pozostały. Odczytywana jest wyłącznie nazwa już obecna w widocznym TEXT, bez przechodzenia za odnośnikiem. Znacznik `TOOLTIP:` jest otoczką tej nazwy; zmiana nie otwiera ani nie pobiera treści tooltipu. Nie zmieniono modeli, walidacji widgetów, callbacków ani mechanizmu rozwijania.

Zmienione pliki produkcyjne: wyłącznie `native/map_country_public_text.inc`. Dwa fixtures, `map_country_public_text_selftest.c` oraz `map_country_panel_selftest.c`, obejmują 23 unikalne odrzucone nazwy, dokładne pary Name:Type/NBSP, składnię źródłową i przekształconą oraz odmowy uszkodzonych kluczy, rodzin i resetów. Panel fixture wykonuje rzeczywisty parser, visit, pair oraz świeży odczyt podpisu na własnej pamięci; zewnętrzne API sesji jest jawnie podstawione i odmawia. Nie jest to samodzielny dowód runtime powiązania kraju/Itemu.

Wykorzystano [istniejący kontrakt i raporty Ghidry](zawartosc-kategorie-kontrakt-20261004.md). Ghidra potwierdza adapter `1572AC0` do formattera `15976A0`, lecz istniejące raporty nie opisują jego wszystkich gałęzi. Osobny switch konceptu `1597C40` nie jest dowodem składni publicznych nazw. Nie dopisywano rodzin na podstawie tego switcha; każdą nową rodzinę potwierdził bieżący publiczny TEXT. Nowa dekompilacja nie była potrzebna do tej zmiany własnego parsera.

Niezależny read-only review trzech zmienionych plików nie znalazł blokera. Core, ProductionProbe i ContentCategoriesProbe przeszły Werror. Jeden celowany przebieg PublicText801/Panel282 = **1083 PASS**, native0/private0. Pierwszy sandbox odmówił zapisu cache kompilatora; dokładnie ten sam przebieg ponowiono po terminalowej zgodzie. Nie powtarzano niezmienionych testów2D27. Nie uruchomiono dodatkowej EU5. Zainstalowana DLL nadal jest Core2D27; odczyt nowych nazw z NVDA pozostaje do próby po przygotowaniu i instalacji poprawki. Poprzednie dwa raporty testów zachowano w `build/reports/2D27-before-public-name-families/`, a wcześniejszą sondę jako `build/EU5AccessContentCategoriesProbe.2D27-before-public-name-families.exe`.

Gotowa CoreC3F8: SHA256 `C3F8A3CE9C6C34D8944E5E2920F2E00A271EF9066EA294B9E29BB8EEE7908C3E`,831488B; zachowana `build/EU5AccessCore.C3F8-public-name-families.dll`, hash kopii zgodny.

[Końcowy proof nowego czytnika](../build/reports/content-names-fixed-C3F8-33080-20261004.txt) w tej samej sesji i rozwiniętym Prawosławiu potwierdził 6/6 nagłówków, 47/47 dzieci current1/stable1 i zero odmów. Wcześniejsze trzy nieczytelne pary Name:Type również są current. Native0/private0/scans0; exit0. Odczyt aktualnych nagłówków transakcją mowy także readable1, expanded zgodne. To nowy produkcyjny parser/reader w ograniczonym RPM przy nadal zainstalowanej2D27, nie ocena NVDA nowej DLL.

## Następny krok

Użytkownik został poproszony o zamknięcie gry, lecz zamiast potwierdzenia zapytał: „Czy jesteś w stanie zweryfikować wpisy w nie rozwiniętych kategoriach tak żeby nie trzeba było ręcznie potwierdzać każdej kategorii w każdym innym kraju?” Instalację CoreC3F8 przesunięto do zakończenia tej analizy. Nadal działa sesja33080 z zainstalowaną Core2D27; pytanie nie jest potwierdzeniem zamknięcia.

Pierwszy krok tej analizy dał [potwierdzony katalog modeli](../build/reports/content-model-catalogue-33080-20261004.txt), exit0. Świeżo zweryfikowane exactEXE i creation33080, source1714/countryCB/page3/locale1. Content GameLobby+590 zawiera siedem modeli Category: sześć niepustych i jeden pusty, łącznie159 Itemów. Liczby w kolejności modeli:66,2,21,47,0,15,8. Dwie pełne uporządkowane próbki były zgodne; sprawdzono exactVT modeli, pełną referencję wybranego kraju, source/layout/locale oraz unikalność Itemów wewnątrz każdej kategorii. Wynik obejmuje także model kategorii bez widocznych wpisów; nie wymaga ręcznego rozwinięcia wszystkich sześciu list. Native0/payload0/publicNames0/scans0 — żadnego Item+10, formatowania nazw lub wywołania gry.

Nowy diagnostyczny tryb `--content-models` przeszedł Werror. Po AccessDenied cache powtórzono kompilację za terminalową zgodą; poprzednią sondę C3F8 zachowano. Niezależny read-only review nie znalazł blokera w bounds, dwóch uporządkowanych próbkach, pustych wektorach Itemów, powiązaniu kraju i cleanup. Ten wynik potwierdza metadane bieżącego kraju. Nie jest dowodem poprawnego tekstu niewidocznych wpisów ani kompletności wszystkich krajów.

Następny krok to dokończenie celowanej Ghidry `15976A0/1572AC0` wspólnego formattera w istniejącym TEMP zgodnego EXE, bez pełnej autoanalizy, oraz powiązanie kontraktu formatów z potwierdzonym katalogiem modeli. Ghidra nadal w pracy; nowych wyników jeszcze nie zapisano. Nie przedstawiamy samego członkostwa i metadanych modelu jako potwierdzenia wszystkich rodzin formattera lub GUI każdego innego kraju. Nie rozwijamy kategorii ani nie zmieniamy kraju automatycznie.

Po analizie przed instalacją pozostają niezależne zeroEU5/exactEXE/manifest4 i kopia Core2D27 oraz kontrola launchera. Każdy kolejny start asystenta wymaga nowej, jednorazowej terminalowej zgody bez prefix. SI_INPUT_ACTIONS_ENABLED=0; nie wybrano Graj, nie użyto OCR ani stałego procesu pomocniczego. Odczyt nowych nazw pozostaje do próby NVDA; liczników i rozwijania/zwijania nie powtarzamy bez nowej potrzeby.

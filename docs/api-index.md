# Indeks API EU5 Access

**10 grudnia, Core 06C2:** [adaptacyjny odczyt frontendu](odczyt-adaptacyjny-20261210.md).
W DLL identyfikacja RTTI, kandydaci na rejestr kontekstów i wspólny
odczyt publicznych widżetów korzystają z bieżącego obrazu. Ścieżka
aktywnych wywołań nadal wymaga dokładnego profilu 5D52.

**10 grudnia, Core 3F6C:** [angielski odczyt frontendu](odczyt-adaptacyjny-20261210.md#odczyt-po-angielsku).
Publiczne podpisy potwierdzają spójny wariant języka menu.
Wspólna kontrola dialogów odczytu korzysta z bieżącej klasy widżetu.

**5D52, 2 grudnia:** [Core AFFA zainstalowany](zamykanie-testera-5d52-20261202.md).
Produkcja obejmuje tester, menu z dodatkowymi pozycjami i dokument Twórców.
Zamknięcie testera przez Escape potwierdzono na 4EA3, a przez Enter na AFFA. AFFA dodaje
odczyt właściwych gałęzi Kontynuuj, Mody i DLC, konta oraz informacji
o wersji i sumie przez [czytnik menu](../native/db67_menu_extras.inc).
Punkt wejścia: [core 5D52](../native/core_5d52_read_stage.c).

**9 grudnia, odbiór Core CDD7:** [wspólna lista zwykłych przycisków](wspolna-nawigacja-5d52-20261208.md).
Potwierdzony zakres grupy, bezpośredni Textbox i ponowna walidacja
wybranej pozycji. Potwierdzono Enter na „OK”, powrót do menu i odsłuch NVDA.

**9 grudnia, badanie frontendu:** [wspólny odczyt okien](wspolny-frontend-5d52-20261209.md)
wiąże metadane korzeni, warstw i priorytetu ze wspólnym kolektorem.
Core 2706 korzysta z tych metadanych i [wspólnego czytnika nagłówka i zakładek](../native/compat_5d52_overlay_chrome.inc)
dla odsłoniętych Ustawień i Osiągnięć. Podpisy pochodzą z Textboxów
w publicznym nagłówku i widocznym wnętrzu przycisku zakładki. Użytkownik
potwierdził nawigację odczytową z NVDA w obu oknach.

**9 grudnia, Core 712B:** [odczyt treści frontendu](wspolny-frontend-5d52-20261209.md#treść-i-osobne-obszary-nawigacji-w-core-712b)
łączy aktualną powierzchnię i wąskie listy źródeł nagłówków, opcji,
wartości i wierszy. Ustawienia i Osiągnięcia dodają obszar treści.
Wczytywanie i rekomendacje używają jednej reguły dla widoku zastępującego menu.

**9 grudnia, Core 4451:** [kontrolki Ustawień](wspolny-frontend-5d52-20261209.md#stan-pól-wyboru-karty-i-zamknięcie-ustawień)
korzystają z materializowanego stanu checkboxa oraz nowego układu
wyrażeń GUI 5D52. Karta i czyste zamknięcie mają wspólny transport
HWND i niezależne warunki potwierdzenia skutku.

**9 grudnia, kandydat 8569:** [edycja i akcje frontendu](wspolny-frontend-5d52-20261209.md#próbna-edycja-i-akcje-frontendu).
Spacja dla zwykłego pola wyboru, natywna stopka Ustawień, filtry i
zamknięcie Osiągnięć oraz Wstecz dla dwóch widoków. Wspólny aktor
przyjmuje wiązania zarządzane i wąski wariant zdarzenia z pojedynczym
callbackiem. Zakres statyki i sprawdzeń lokalnych podano w raporcie.

**9 grudnia, Core ECD7:** [wspólny kolektor widżetów i zmiana wartości](wspolny-frontend-5d52-20261209.md#wspólny-kolektor-i-edycja-wartości).
Jedno przejście dla rodzin widżetów na publicznych powierzchniach.
Wiązania zmiany zwykłych wartości, grup, filtra zapisów i scenariusza
mają osobne potwierdzenia stanu. Kompilacja i fixture bez uruchamiania gry.

**9 grudnia, Core 0A1C zainstalowany do próby:** [poprawka menu i Twórców](wspolny-frontend-5d52-20261209.md#poprawka-menu-i-twórców).
Widoczny dokument Twórców zachowuje obsługę przy ukrytym menu.
Enter otwiera Ustawienia, Osiągnięcia albo Wczytaj grę po potwierdzeniu
bieżącego celu i skutku.

**9 grudnia, Core 0AA6:** [odczyt i edycja Ustawień](wspolny-frontend-5d52-20261209.md#poprawka-odczytu-i-edycji-ustawień).
Kolektor oddziela tekst przycisku od celu akcji. Wiązania dopuszczają
zaobserwowaną parę callbacków pola wyboru i własny panel zamkniętego
selektora. Sonda Grafiki potwierdziła metadane listy, pola i suwaka.

**9 grudnia, Twórcy:** [potwierdzone otwarcie i powrót myszą](tworcy-aktywacja-5d52-20261202.md#otwarcie-i-powrót-myszą--9-grudnia).
Sonda wiąże oba modele przycisków, złożony „Wstecz” oraz zmianę widoku
i dokumentu w jednej sesji. [Próbny Core FF90](tworcy-aktywacja-5d52-20261202.md#próba-klawiatury-na-ff90--9-grudnia)
podłącza pełne zdarzenie z weryfikacją GUI. Użytkownik potwierdził trasę
klawiaturą, a sonda i odczyt ACK potwierdziły powrót do menu.

**Przed wymianą Core 2307** odmawiał na bramce DB67.
[Weryfikacja menu i ekranów przed kampanią](weryfikacja-frontendu-5d52-20261202.md)
zawiera trzy porównania profili, cztery dodatkowe kandydaty RTTI i
statycznego świadka Textbox `+3C0`. To etap przed pomiarem w grze.

**2 grudnia:** [katalog GUI i raport aktualizacji](katalog-i-aktualizacje-gui.md)
dla EXE 5D52 / Steam build 26655995. Warsztat ponownie wyznacza RTTI,
porównuje deklaracje i wskazuje kontrakty do weryfikacji. Status DB67
poniżej opisuje wcześniejszy profil DLL.

**12 listopada:** zainstalowany Core2307: [pełny dokument Twórców, odczyty menu i własny tooltip](tworcy-menu-odczyt-db67-20261112.md). W BBFD MCP otworzył Twórców w tle z ACK; odbiór nowego Core przez NVDA/klawiaturę pozostaje do próby. Użytkownik wcześniej potwierdził zamknięcie [testera](tester-db67-20261112.md) w55BC.

Bieżący port EXE DB67/build26377361: [raport zgodności](zgodnosc-eu5-db67-20261111.md).
Zainstalowany Core2307 ma osobny profil DB67; kontrakty C0DB poniżej nie są automatycznie przeniesione.
Warsztat aktualizacji: [generator typów RTTI](../tools/derive_eu5_gui_types.py) —16 ról z bieżącego EXE, SHA256 przed/po, odmowa braków/niejednoznaczności; pola i ABI pozostają osobnymi kontraktami. [Mechanizmy CK3 i wynik próby DB67](ck3-zgodnosc-aktualizacje-20261111.md), [procedura](metoda-kontraktow.md#po-aktualizacji-exe).


Indeks badań i własnego kodu. Układ i zależności uporządkowano ponownie
18 października 2026 na podstawie istniejących plików, bez nowego badania gry.
Nie jest oficjalnym SDK; datę i zakres dowodów podaje każdy wpis. Poza osobną sekcją DB67 skróty RVA/offsety dotyczą wyłącznie EXE
SHA256 **C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF**.
**11 listopada 2026:** EXE DB67ACCA… / build26377361, zainstalowany ograniczony Core362D. Historyczne kontrakty C0DB nie są potwierdzone w całości. Początkowa odmowa starego MCP pozostaje [historycznym wynikiem](mcp-diagnostyka-542f-20261028.md#core-0217-i-sprawdzenie-11-listopada-2026); profile serwera zaktualizowano i potwierdzono pochodzenie plików nowej instalacji, bez próby w grze.

Adresy obiektów nie przechodzą między procesami. Przed użyciem kontraktu
sprawdź aktualny EXE, pełny raport, kod i żywe powiązania.

RVA i offsety zapisano szesnastkowo, także tam, gdzie raport pomija `0x`.
ACK oznacza potwierdzenie wyniku w świeżym stanie gry; VT — tablicę metod
wirtualnych; HWND — główne okno gry i jego wątek; MCC — akcję kategorii
Zawartości; MCO — odczyt liczników Podsumowania. Sam indeks nie jest
instrukcją wywoływania metod poza ich pełnymi warunkami.

[STATUS](../STATUS.md): ostatnia instalacja i zakres NVDA.
[Uzgodnienia](uzgodnienia-obslugi.md): klawisze i skutki.
[Katalog](README.md): pozostałe raporty.
[Mapa wspólnych kontraktów](kontrakty-wspolne.md): zależności, odbiorcy i granice.
[Metoda kontraktów](metoda-kontraktow.md): przebieg badania i wymagane pola opisu.

Każdy wpis wskazuje mechanizm, kod, źródło i ograniczenie. Statyka Ghidry,
instrukcje Capstone, fixtures oraz próby runtime/NVDA są osobnymi dowodami.
Starsze raporty zachowują stare „bieżące” stany; najnowsze poprawki wskazano
osobno. Numerów historycznych PID i testów nie trzeba ponownie mierzyć.

## Izolowany etap DB67

13 listopada: [pomiary do portu pełnego panelu Modów/DLC](mody-dlc-port-db67-20261113.md)
zakończone: zwykłe otwarcie, zakładka DLC i powrót; jednoznaczne wiązanie
callback/model oraz metadane źródeł list. Moduły badawcze mają80 kontroli
PASS/-Werror; nie są kontraktem pełnego odczytu ani akcji w DLL. Stary
kontrakt C0DB niżej pozostaje historyczny. Core2307 nie został wymieniony.

Zainstalowany **Core2307941AC9ED**, EXE DB67/build 26377361, zastąpił CoreBBFD.
Nie przenosi automatycznie kontraktów C0DB opisanych dalej. Obejmuje
tester sprzętu (komunikat i rzeczywisty OK), publiczne menu ID1–9 z osobnymi
uzupełnieniami, pełny dokument Twórców, otwarcie ID8, Wstecz ID16 i MCP.
Inne natywne akcje menu i okna pozostają poza etapem.
[Bieżąca poprawka i zakres instalacji](tworcy-menu-odczyt-db67-20261112.md),
[poprzedni etap Core362D](zgodnosc-eu5-db67-20261111.md#instalacja-core362d-i-pointowy-preflight).

| Mechanizm | Kod / odbiorcy | Granica kontraktu |
| --- | --- | --- |
| Tester sprzętu DB67 | [czytnik](../native/db67_tester_reader.inc), [kontroler](../native/db67_tester_control.inc), [kolejność wywołania](../native/db67_tester_dispatch.inc) → worker/klawiatura | exact publiczny szablon26, typed rekord OK i callback9ED9710 na HWND; odrębny ACK; [właściciel](tester-db67-20261112.md) |
| Izolowany profil i entry | [stage profile](../native/db67_stage_profile.h), [stage Core](../native/db67_stage_core.c), [wspólne typy](../native/db67_stage.h) | exact DB67/PE, historyczny TU jako READONLY_RESEARCH, bez dawnego AutoRun |
| Publiczny odczyt i stan | [reader](../native/db67_stage_reader.inc) → worker, aktor | semantyka czytnika 542F, 2 korzenie, ID1–9, zero prywatnych payloadów i ID0, osobny binding Wstecz / obu powierzchni |
| Dokument Twórców DB67 | [czytnik dokumentu](../native/db67_credits_content.inc) → worker/klawiatura | unikalny Textbox pod credits_scroll_area, zachowany PdxString/parser, wąska walidacja źródła i Back; runtime2312 wierszy i zamknięta odmowa, NVDA pending |
| Uzupełnienia menu DB67 | [czytnik](../native/db67_menu_extras.inc) → worker, prywatna mowa | dwie gałęzie Kontynuuj, publiczne GUI konta bez SDK/logowania wartości, Mods odczytowo, version_label i guard schowka; [właściciel](tworcy-menu-odczyt-db67-20261112.md) |
| Warsztat portu Modów/DLC DB67 | [kolektor](../native/db67_mods_metadata.inc), [binder](../native/db67_mods_binding.inc), [katalog metadanych](../native/db67_mods_catalog_metadata.inc) → [sonda](../native/db67_mods_probe.c) i fixtures | wyłącznie badanie odczytowe, odrębne zakresy RDS, bez tekstu/wywołań gry; właściciel [portu](mody-dlc-port-db67-20261113.md) rozdziela stan, wiązanie, źródła i brakujące dowody akcji; poza produkcyjnym Core |
| Własny zwykły tooltip | [konteksty](../native/db67_stage_reader.inc) → wyłącznie aktor Twórcy/Wstecz | jeden dokładny rekord1CC, publiczne źródło i własny root, pozostałe listy puste, oba NativePick nadalNULL; bez ukrywania lub odczytu treści |
| Mode i wejście | [Mode](../native/db67_mode.inc), [input readiness](../native/db67_input_readiness.inc) → aktor HWND | TLS/provider/model, exact metody, natywne predykaty dopiero po pełnym dopuszczeniu |
| Niezależne korzenie tooltipów | [binder/geometria](../native/db67_stage_reader.inc) → tester, native menu/Twórcy | context+D8 i E0: dwa niezależne korzenie, parent0 dla tooltip_root; rzeczywisty picker rozstrzyga zasłonięcie; [diagnoza](tester-db67-20261112.md#odmowa-ok-w-d72f-i-poprawka-55bc) |
| Preflight i picker | [metadata](../native/db67_native_preflight.inc), [punktowy picker](../native/db67_stage_picker_point.inc) → dispatch | stabilizowane granice i rodziny rzeczywiście odwiedzanych gałęzi, proof replay po czystych transformacjach bez aktywnego RDS; wynik NativePick nadal wymagany |
| FlowContainer w pickerze | [rodziny](../native/db67_stage_picker_zero_window.inc), [cache](../native/db67_native_preflight.inc) → tester, menu/Twórcy | exact VT D00F5D8/base Widget0/slot58=90C8E90; bounds i odmowa nieznanych klas zachowane; [właściciel i sonda](tworcy-odmowa-db67-20261112.md) |
| Propagacja kind0 | [metadata grafu](../native/db67_propagation_metadata.inc) → native preflight | tylko zmierzone liście ID8/Wstecz i 7 exact non-PushButton przodków, wspólny RDS; bez dopuszczenia animacji |
| Animacje initial/release | [getter growth](../native/db67_animation_contract_growth.inc) → native preflight/dispatch | zachowane sourceproof tego żądania, exact kopia callbacka, pusty batch158 przez natywny allocator; 1361 PASS, bez native ACK jeszcze |
| Dalsza ścieżka Textboxu / alokator | [sonda dokumentu v2](../native/compat_db67_credits_metadata_probe_v2.c), [PE/RTTI typów](../tools/compat_20261111/credits_picker_types.py) → warsztat portu | 19 PASS; 4 publiczne Textboxy i exact alokator, 1 pominięty ScrollBar; pełne pokrycie=false, bez odczytu treści/wnętrza kontrolera i bez native calls. [Próba odwrotna i wynik](zgodnosc-eu5-db67-20261111.md#dokończenie-próby-odwrotnej-i-metadane-dokumentu) |
| Pełne zdarzenie | [aktor](../native/db67_stage_actor.inc), [native](../native/db67_stage_native.inc), [dispatch](../native/db67_stage_dispatch.inc) | wyłącznie ID8/16, świeży ticket/okno/wątek, press/release, odrębny wynik od ACK |
| Sterowanie i wynik | [worker](../native/db67_stage_worker.inc), [keyhook](../native/db67_stage_keyhook.inc) | osobne pochodzenie MCP/fizyczne, jeden odbiorca wyników, oba człony ACK, fault wyłącza akcje i zachowuje odczyt |
| Budowa i izolacja | [builder](../tools/Build-EU5Db67Stage.ps1), [domknięcie źródeł](../tools/compat_20261111/Get-Db67StageSources.ps1) | 13 fixtures,69465 PASS, -Werror, zamrożona baza; audyt definicji IR i link tego samego pliku |
| Instalacja i pochodzenie MCP | [instalator DB67](../tools/Update-EU5Db67StageCore.ps1), [profile MCP](../tools/mcp_eu5/winpipe.py) | zamknięta gra, EXE/4 pliki/receipt/rollback; exact pary EXE/tag, 28 testów, bez nowego startu |

Historyczny wynik Core362D: [budowa 101714-004](../build/db67-stage-20261111/20261111-101714-004/receipt.json):
**68178 PASS**. Audyt IR potwierdza brak wskazanych nazwanych definicji starych
odbiorników oraz obecność nowych entry/aktora/keyhooka; nie wyklucza inliningu
ani nie dowodzi całego grafu wywołań lub natywnego ABI.
[Połączony pomiar propagacji i animacji](../build/reports/compat-animation-probe-runtime-20261111-menu-054048-6264888.json)
potwierdził zamknięty graf, który jest już przeniesiony do preflightu.
Core362D dopuszcza zmierzoną rodzinę callbacków przez wspólny proof
initial/release. Preflight punktowy nie dopuszcza nieznanej dalszej ścieżki
Text/material, lecz może wykluczyć ją po potwierdzonych granicach native.
Instalacja zakończona; **brak startu, nowego ACK DLL/MCP i odbioru NVDA**.
Pozostałe okna/dokument nadal poza tym etapem. Szczegóły i historyczne
odmowy wcześniejszych kandydatów pozostają w raporcie właścicielskim.

## Szybkie wyszukiwanie

Wykorzystanie w metodzie i eksperymencie DLL: [publiczne podpisy menu i Wstecz Twórców](podpisy-przyciskow-wdrozenie-20261024.md).
28 października przywrócono bazę542F; narzędzia offline pozostają.
[Powrót i wdrożenie kanału diagnostycznego MCP](mcp-diagnostyka-542f-20261028.md).
Raport właścicielski oraz STATUS określają bieżący stan kodu, pomiarów,
instalacji i NVDA; poniższe eksperymenty zachowują swój zakres historyczny.

Próba narzędziowa CK3: [dziesięć przycisków menu offline](proba-ck3-menu-dziesiec-20261024.md),
10 zewnętrznych przycisków,9 prostych poddrzew/18 węzłów i9 podpisów PL
zgodnych z archiwum. Kontynuuj pozostaje jawną odmową pełnego poddrzewa;
bez zmiany kontraktu runtime lub DLL.

| Temat | Sekcja |
| --- | --- |
| Wspólne mechanizmy i wpływ zmian | [Mapa kontraktów](kontrakty-wspolne.md#zależności-i-odbiorcy) |
| Opisywanie i weryfikacja nowego kontraktu | [Metoda](metoda-kontraktow.md) |
| Korzenie GUI, PdxString, klawiatura, mowa, transport | [Fundament](#fundament-gui-tekst-wejście-i-transport) |
| Menu, tester, Twórcy, Osiągnięcia | [Menu i proste okna](#menu-i-proste-okna) |
| Rejestracja, dokumenty, logowanie, profil | [Konto](#konto-i-dokumenty) |
| Wartości ustawień, zapis, kwarantanna remapu | [Ustawienia](#ustawienia) |
| Wczytywanie, powitanie, rekomendacje | [Frontend](#wczytywanie-i-frontend-nowej-gry) |
| Źródło krajów, geografia, nazwy, wybór | [Mapa](#mapa-lista-geografia-wybór-i-informacje) |
| Zasady gry, reguły, panel i BUSY | [Zasady](#zasady-gry) |
| Zakładki kraju i ich tekst | [Pięć zakładek](#pięć-zakładek-i-semantyka-tekstu) |
| Liczniki | [Podsumowanie](#podsumowanie-odczytowe-liczniki) |
| Rozwijanie kategorii i nazwy wpisów | [Zawartość](#zawartość-rozwijanie-i-publiczne-dzieci) |
| Źródła, panel i zagnieżdżenia tooltipów | [Tooltipy](#tooltipy--panel-i-wspólny-silnik) |
| Instalacja, pomiary, PL/EN, kanał asystenta | [Narzędzia i kierunki](#instalacja-narzędzia-i-niewdrożone-kierunki) |

## Fundament: GUI, tekst, wejście i transport

Przed zmianą wspólnego mechanizmu sprawdź [mapę zależności](kontrakty-wspolne.md).
Dokumentuje ona również wspólne warunki realizowane w osobnych modułach;
nie oznacza jednego resolvera modeli, widoczności lub aktywacji.

### Korzenie i stan GUI

- Rejestr75DE0A8/stride16: byte+8 oznacza obsadzenie, nie widoczność. Ghidra i instrukcje85CC40 ustawiają tylko0, więc nieobsadzony slot może zachować dawny pointer.31D0CD0 zapisuje nowy pointer/1;31A09C0 nie używa pointera przy0. Po Zastosuj PID41480 miał żywe sloty0/2 i nieobsadzony1 ze starym pointerem. gui_root_slot_context() pomija go bez dereferencji; byte1, ścisłe padding, pełne stabilne dwie tablice, unikalne korzenie i pozostałe bramki wymagane. [Pomiar i korekta](mody-dlc-zastosuj-20261006.md#pierwsza-próba-i-korekta-tablicy-korzeni).

- CPdxGuiWidget, dzieci i konteksty: [gui_root_discovery.inc](../native/gui_root_discovery.inc), [rdzeń](../native/eu5access_inprocess.c).
- [Odzyskanie grafu przy otwartych Ustawieniach](../build/reports/frontend-settings-recovery-regression-20261008.md): narrow discovery zachowuje sprawdzony frontend także dla CONTEXT_BLOCKED; nie otwiera to wejścia menu. Brak root_snapshot/zmienione korzenie przed kontrolerami uruchamia wyłącznie wąskie odzyskiwanie, z ogólną odmową. TRUE z ld_step nie jest dowodem Load; ACK wymaga ID2 i dodatniego dokumentu. Własny routing, fixture646 i pomiar dwóch snapshotów PID52560; instalacja/odbiór w STATUS.
- Pole +0xD8: 20 bitów flag, normalizacja `raw & 0x000FFFFF`; para menu 0x4018/0x24018. Nie dopisywać przypadkowych górnych bitów i nie uznawać pary za dowód aktywności dowolnego przycisku.
- FindChild: rejestracja 3C3B70 → wrapper 31042E0 → 30E80C0 → 8D9A20. IsVisible (6B2D50) sprawdza bit 3; nie dowodzi zasłonięcia. Metody nazwanego szukania alokują — wąski odczyt struktury nie wymaga ich wywołania.
- Źródło: [API GUI — analiza statyczna](odpowiedniki-api-civ-v-eu5-20260930.md), [konteksty](konteksty-gui-eu5-20260930.md), [normalizacja](pola-stanu-i-ocr-paneli-20260930.md), [wczesny tester](wczesniejszy-start-testera-20261001.md).
- Pauza proxy 2 s i wąskie odkrywanie korzeni przez 60 s to stan zainstalowanej wersji, nie gwarancja każdego startu. Jednokorzeniowy powrót menu: [ograniczony wyjątek](powrot-z-mapy-menu-20261003.md), nigdy ogólna heurystyka.

### PdxString i publiczny tekst

- [Usunięcie powtórzeń w menu, kandydat93E3](menu-usuniecie-powtorzen-20261028.md): legacy Textbox/owning_button/read_chain dla ID1–9 zastąpione przez niezmieniony binder, z mostem obu zachowanych łańcuchów i pozostawieniem D8/nazw. Snapshoty, shape, kotwice i bramki stanu bez zmian.4294 PASS/Werror; wspólny fixture BE00 →93E3:0,552 →0,460ms,1428 →1194 RPM. Kandydat niezainstalowany, bez nowego runtime/NVDA; aktualna instalacja w STATUS.

- [Koszt menu i dalsze adaptery,28 października](menu-koszt-odczytu-i-dalsze-adaptery-20261028.md): produkcyjny `read_menu()` na identycznym fixture542F/BE00, mediana0,186ms →0,540ms i499 →1428 RPM. Więcej dowodów tożsamości i stabilności; brak przyspieszenia w tym zakresie. Pomiar własnego procesu, bez EU5/globalnych korzeni/NVDA. Raport określa kandydatów i odmienne kształty kolejnych okien; wspólny podpis nie zastępuje dokumentów/modeli. [Narzędzie](../tools/Measure-EU5MenuRead.ps1) zachowuje hashe źródeł i surowe próbki.

- [Wspólne wiązanie publicznego podpisu](podpisy-przyciskow-wdrozenie-20261024.md): menu ID1–9 i Wstecz Twórców, z osobnymi adapterami w Core BE00. Dedykowany Textbox, typ, rodzic, członkostwo, kontekst i niezmienność; pełny bieżący podpis albo odmowa, bez wywołań lokalizatora. Limit63 jednostek UTF-16, bez obcinania. Kontynuuj, treść dokumentu Twórców i pola prywatne pozostają poza wspólnym wariantem. Testy, instalacja i odbiór użytkownika zakończone28 października, w tym odczyt NVDA i Home/End dokumentu. Granice dowodów opisuje raport; nie jest to deklaracja pełnej wielojęzyczności.

- [Lokalizacja podpisu menu](menu-lokalizacja-podpisu-20261024.md): zarejestrowany parser328A6A0 →3289220 →352D9E0/357C660 →skompilowany obiekt VT657D1F8, wykonanie3289870/352EA10 i typed Any do właściwości. Observer328A050 ponownie kompiluje po zmianie języka.4/4 prostych kluczy PL zgodnych z archiwum; statyka Ghidra/instrukcje, bez świeżego runtime lub wywołań gry. raw_text917 dzieli kompilator; wyjątek diagnostyki brakującego klucza nie dowodzi obejścia tłumaczenia.

- [Przekazanie text przycisku do dziecka](proba-ck3-menu-offline-20261024.md#przekazanie-podpisu-przycisku-do-dziecka): statyka Ghidra12.1.4/instrukcje C0DB,8F →32929C0 →button+908/VT248 →323AFE0 →VT280/3233680 →Textbox3C8 dla VT630BC60. To dedykowany odbiorca, nie ogólne dziedziczenie text przez potomków. Lokalizację uzupełnia późniejszy raport powyżej, symboliczna nazwa fabryki nadal niepełna; brak nowego runtime lub dopuszczenia wywołań. Wspólny setter edytorów nie rozszerza publicznego logowania.

- [pdx_string.inc](../native/pdx_string.inc): pdx_read_utf8(), nagłówek 16 B, tag w bajcie +0x0F. Inline length≤14; wariant heap ma pointer+0, length+0x08 i capacity+0x0C. Dwa zgodne odczyty, NUL, ograniczenia długości i UTF-8; bez zgadywania po bajtach wskaźnika.
- Ghidra: 371EA90 i konsument Twórców 2BD86A0: [odczyt Twórców](odczyt-tworcy-20261002.md).
- [map_country_public_text.inc](../native/map_country_public_text.inc): rozpoznane style, odnośniki i zweryfikowane rodziny publicznych nazw. Nie pobiera body tooltipów. Nieznany format, klucz, ikona lub znak kontrolny powodują odmowę, bez wymyślonego podpisu.
- [Semantyka pól](panel-kraju-semantyka-pol-20261004.md), [treści stron](tresci-zakladek-kraju-i-czas-drzewa-20261004.md), [formaty 164F](wspolna-weryfikacja-zawartosci-20261004.md).
- Natywny formatter zwracający własny PdxString wymaga potwierdzenia własności alokacji i zwolnienia (5B09350); worker nie zwalnia cudzej alokacji.
- [Parser tooltipów](../native/tooltip_document.c) jest też używany dla publicznych opisów [Zasad gry](zasady-gry-wszystkie-zakladki-i-panel-20261015.md). Zmiana parsera wymaga przeglądu obu odbiorców; nie obejmuje prywatnych edytorów lub nazw zestawów z modelu.

### Zakres zależności czystego odczytu

- [read_dependency_scope.inc](../native/read_dependency_scope.inc): K-READ z [mapy kontraktów](kontrakty-wspolne.md#k-read). Lokalna próbka powtarzanych odczytów, dwie końcowe kontrole wszystkich zależności/czytelności; bez scope przez native call, akcję, klatkę, mowę lub kolejny klawisz. Reentrancy i mutacja odmawiają, wynik częściowy jest usuwany. To nie blokada stanu gry.
- Odbiorcy i datowane dowody: [źródło tooltipu lobby](../build/reports/tooltip-map-source-contract-20261014.md), [zakładki kraju](zakladki-kraju-szybszy-odczyt-20261014.md), [liczniki Podsumowania](podsumowanie-szybsze-przygotowanie-licznikow-20261014.md), [stan i treść Zasad](zasady-gry-stabilnosc-odczytu-20261015.md). Wrappery z pełną drogą po przekroczeniu pojemności uruchamiają dawny czytnik od nowa; mutacja jej nie dopuszcza. `_sample` nie publikuje wyniku bez finalizacji scope właściciela. NVDA i aktualna instalacja wyłącznie w STATUS.

### Klawiatura i mowa

- Rdzeń: navigation_event_with_shift(), gate_input_mode(), input_allowed(), pause_event(). Jedna kolejka, held/swallowed i własność down/up. Hook nie skanuje/loguje ani nie woła RPC NVDA.
- [new_game_input.inc](../native/new_game_input.inc): ng_input_synthetic_block(); syntetyczny Enter blokowany w aktywnej mapie/drzewie/treści, także Spacja w Nowej grze.
- Rdzeń load_speech()/say(): oficjalne testIfRunning/cancelSpeech/speakText w Controller Client. Prywatne kanały formularzy omijają logowanie payloadu; nie uogólniać loggera publicznych komunikatów na dane konta.
- [Nawigacja](nawigacja-w-procesie.md), [kanał w procesie](modul-w-procesie.md), [uzgodnienia](uzgodnienia-obslugi.md).

### Aktywacja na HWND

- [tester_activation.inc](../native/tester_activation.inc): post_activation(), resident ActivationRequest/token/generation, WH_GETMESSAGE oraz kontrola fokusu/pauzy/tożsamości. Transport pozostaje wewnętrzny. [Broker diagnostyczny](mcp-diagnostyka-542f-20261028.md) dostarcza osobne, ograniczone żądania menu/Twórców przez ten sam aktor; fizyczne klawisze zachowują własne reguły. Worker jest jedynym odbiorcą wyników.
- [menu_activation.inc](../native/menu_activation.inc): pełne natywne zdarzenie i wspólne bramki. Button VT 631BF20, slot +68→3291E20; event 12/13 prowadzi przez właściwe sloty DB4560/DB4CF0. Nie zastępować zdarzenia pojedynczym dowolnym callbackiem.
- Picker 30DE7A0, warstwy 3134BA0, konwersje 30DC420/30DC670: używane z aktualną geometrią/stemplami do silnikowego sprawdzenia zasłonięcia, nie do zgadywania kliknięć.
- [Ghidra stanu/pickera](stan-ok-i-warstwy-ghidra-20261001.md), [Ghidra menu](aktywacja-menu-ghidra-20261001.md).
- Zwykłe wejście 300 ms i odebranie z kolejki w 500 ms; żądanie MCC ma osobny potwierdzony termin 3 s. Wyjątek tylko dla tej transakcji: [diagnoza](nazwy-kategorii-i-przerwanie-odczytu-20261004.md), [pierwotny transport](odmowy-licznikow-i-kategorii-20261004.md). Nie rozszerzać terminów wszystkich akcji.

## Menu i proste okna

### Menu, gałąź konta i schowek

- FrontEndMainView; [menu_entries.inc](../native/menu_entries.inc), [menu_account.inc](../native/menu_account.inc), [menu_activation.inc](../native/menu_activation.inc).
- FrontEndMainView.OnSettings: rejestracja 12EA30 → F09770 → EFC520. Używane pełne skompilowane zdarzenie przycisku, nie sam wrapper podany z dowolnym widgetem.
- [menu_info.inc](../native/menu_info.inc), [menu_clipboard.inc](../native/menu_clipboard.inc): rzeczywisty version_label, faza ładowania, menu_copy_info() i CF_UNICODETEXT.
- [Aktywacja](aktywacja-menu-ghidra-20261001.md), [schowek](schowek-i-drzewo-osiagniec-20261002.md), [login_status](logowanie-20261002.md).
- [Zmiana identyfikacji podpisów](podpisy-przyciskow-wdrozenie-20261024.md) obejmuje dziewięć prostych przycisków ID1–9: Core BE00 rozpoznaje dedykowany Textbox bez polskiego literału. Zachowuje ID, kolejność, pozycje opcjonalne i interfejs `read_menu()`; anonimowe Osiągnięcia wymagają jednoznacznego otoczenia. Kontynuuj oraz gałąź konta zachowują osobne zależności językowe. [Audyt języka](zaleznosc-od-jezyka-20261005.md) pozostaje źródłem pozostałych ograniczeń; bieżący stan wdrożenia i prób w raporcie/STATUS, a Loc własnych komunikatów nie dowodzi wielojęzyczności.

### Tester sprzętu: ToolDialogButton

- ToolDialogButton.OnClick: 3C83A0 → 3106740 → model+48 → callback virtual+10. Tożsamość modelu/wektora/owner i stan przycisku są osobnym sprawdzeniem.
- Kod: [tester_activation.inc](../native/tester_activation.inc), czytnik testera w rdzeniu.
- [Model OK](model-ok-testera-20261001.md), [Cancel/wątek](cancel-ok-i-watek-ghidra-20261001.md), [aktywacja/stany](stan-ok-i-warstwy-ghidra-20261001.md), [późniejszy startup](tester-po-rozpoznaniu-menu-20261004.md).
- OK na HWND; ACK wymaga zaniku tego dialogu i menu. Cancel=−1 tłumaczy zamknięcie zwykłym Escape bez OnClick. Kontrolowane OK obsługuje obecnie PL; nie przedstawiać innych wariantów jako odsłuchowo sprawdzonych.

### Mody i DLC

- mods_gui_button poza dziesięcioma środkowymi przyciskami; icon/action_tooltip.title MAIN_MENU_MODS_AND_DLCS, bez textboxa. Polska prezentacja Mody i DLC, stabilny ID18.
- ToggleOpenMods: rejestracja12ED30 → F09870 → EFC670. Typed CFrontEndMainView409 +80 → CModsGui (VT6509548/wtórna6508BB0) +28 → mods_gui. IsModsOpen F09970/EFC640 zwraca BOOL8 w AL według hidden8.
- [Wiązanie](../native/dlc_mods_binding.inc): dm_snapshot(), dm_binding(); [aktor](../native/dlc_mods_activation.inc): dm_menu_state(), request_dm_toggle(); [prezentacja](../native/dlc_mods_controller.inc): dm_step(). Pełne zdarzenie menu na HWND; brak bezpośredniego Toggle/Show/Hide.
- D8 zamkniętego26038 potwierdzono w PID38316 i11236, alpha1/1 także ukrytego. Aktywne26020 potwierdzone w produkcyjnym ACK59BF/PID11236. ACK wymaga tych samych modeli/widgetów i zmiany stanu; zamknięcie także świeżego menu. Użytkownik potwierdził otwarcie i zamknięcie; nie wydzielono odsłuchu zapowiedzi ani obu klawiszy.
- [Otwarcie](mody-dlc-otwarcie-20261006.md), [odczyt i nagłówki](mody-dlc-odczyt-20261006.md), [sonda](../native/dlc_mods_probe.c), [sprawdzenia](../tools/Build-EU5DlcMods.ps1).
- Przygotowany reader: CModsGui167/SelectedId+FC, playsets+C0 strideA8/ID+68, LocalMods+70 **stride140**/type168, wybrane DLC+40 ptrvec/type101. CPdxPtr101: finaltag3/descriptor75F33A8/extractor2B816F0. Nie używać mylonego adaptera strideC0 ani traktować LocalizedName+28 jako PdxString.
- IsEnabled2B7D030: backend8382498→198→68, zestawy+C0 stride70/ID+1C, DLC+28 stride10 i boolean+8 według klucza Entry+18. Nazwy z rzeczywistych TEXT po powiązaniu modelu ze źródłem; bez tooltipów.
- Pełny event nagłówków:3542520, jedno args32 getter35423C0, publiczny literal dlcs/local, requiredUINT32_MAX/kind3/index-1, brak nested/deps/extra. Native HWND + świeże bramki/picker; ACK obie strzałki/lista i świeży dokument. Użytkownik 6 października potwierdził w EB4A cztery obszary, odczyt stanów, rozwijanie/zwijanie i wyjście do menu.
- Edycja przygotowana 6 października: [pełne wiązania](../native/dlc_mods_edit_binding.inc), [edytor/aktor](../native/dlc_mods_edit_activation.inc), [kontrakty i ograniczenia](mody-dlc-edycja-20261006.md). DLC2B81620/type101; Mod2B80C70/type167 z LocalMod168.Id27572E0 **+50**, wpis wybranego modu VT6507EC0/ModID+18/PlaysetID+20. Utwórz ma dwa callbacki2B7F6A0/316B9F0, literal create_playset_editbox, FindChild3104300/AccessParent31041D0/GetText316BA10. Widoczne pole VT656DE80, setter323AFE0/VT248, getter3163500/VT260 wybiera3C8/520 według54B.
- Po dodaniu moda LocalMod pozostaje w źródle, lecz jego karta jest ukryta; widoczny jest wybrany ModsPlaysetEntry102. CPdxPtr102: descriptor75F33E0/extractor2B817D0. ModifiableMods2B80AD0 wskazuje playset+28 ptrvec; GetLoadOrder2B81080 zwraca zero-based Entry+1C. Dwie listy prezentacji: wybrane sortowane tym polem, dostępne spoza wybranych. Unikalne ID, członkostwo i kompletność obu źródeł obowiązkowe. ACK po ID, nie po dawnym adresie LocalMod. Rzeczywiste usuwanie: primary checkbox2B80C90/type102, deps102/102, nested Id1107200 (+18), receiver Playset2B81440 (owner+10/ID+20) →2B7E800/backend2F03160 i odświeżenie2B7E850. Nie używać prawego kliknięcia karty. Celowana Ghidra oraz odczyt PID4612 potwierdziły te wiązania bez wywołania akcji.
- Własna standardowa lista zestawów używa osobno sprawdzonych SetSelectedId2B7A820 → SetActiveId2B7A700, w kolejności native wiersza. Zgodne katalogi frontend/backend, IsEditable2B7E720 (ID≠1), InteractionsAllowed2B7A850 (+148=0), tożsamość, powierzchnia i picker obowiązkowe. Nie aktywować ukrytych wierszy dropdownu. Nazwa/payload wyłącznie prywatnym kanałem, bez logów.
- Zapisz2B7FF40 →2B7AE40 (możliwe osobne ostrzeżenie) →2B7B090 →backend2F041F0/job2F15C40. +14A nie dowodzi trwałego zapisu. Create2B7A8E0/backend2F06FC0 tworzy draft, a2F0EA00 aktualizuje tekst statusu. Użytkownik potwierdził wybór/tworzenie zestawu, DLC, obie listy modów, dodanie/usunięcie i numerację. PID48796: native Zapisz/ACK oraz komunikat użytkownika; niezależny plik485→1273 bajty/1→2 zestawy, nowy z3 wpisami modów, zmienione DLC. Sonda pliku dopuszcza brak isActive i raportuje go jako brak pola (active=-1), bez zgadywania wartości. Ta próba4C42 nie obejmowała osobnego ostrzeżenia/Zastosuj/restartu.
- Zastosuj85B6: wrapper2B7FF00/type167 →2B7B340 →2B7AD40 (zapis, busy+148, sygnał0CE8, Game/SplashScreen). CanApplyA89A80 →2B7ADE0; ApplyTextAA5000 →A89910. Kontroler i pełny primary event ponownie sprawdzane na HWND. Drugi Enter w15s przypina ten sam draft i stan; SHA256 tylko w pamięci. Wynik do180s: świeże stabilne menu, zakończona faza zasobów, busy0/CanApply0, zgodny aktywny zestaw. Osobne playset_warning_message wykrywane, bez obsługi jego OK lub automatycznej akceptacji. Kod: native/dlc_mods_apply.inc, dlc_mods_edit_activation.inc, dlc_mods_controller.inc. Ghidra + instrukcje + produkcyjny odczyt PID48796;2751 PASS bez akcji EU5/NVDA. Instalacja i zakres próby użytkownika: najwyższy STATUS. [Kontrakt](mody-dlc-zastosuj-20261006.md).
- Fokus nagłówków: fizycznie w aktywnym mods_gui. Po ukryciu wyłącznie sprawdzony potomek tego samego mods_gui26038 może pozostać fokusem kontekstu menu; nie jest celem aktywacji. dm_menu_return_ready() wymaga dwukrotnie zgodnego menu, powierzchni i tożsamości panelu, także przy zamknięciu poza dostępnością. Oczekiwanie nie przekracza3s. Zgłoszona utrata nawigacji okazała się otwartym panelem po Escape/pauzie/OCR; powrót po pracy z listami potwierdzony przez użytkownika. Drogi zewnętrznego zamknięcia i zachowanego ukrytego fokusu nie sprawdzono osobno.

- Menu przejściowe8775 po Zastosuj: dap_menu_phase() oddziela sprawdzony odczyt GUI od zakończenia/pinu zestawu. Świeży dm_snapshot closed + progress + dwukrotny lg_menu_return + LoadingProbe ACTIVE/READY/ABSENT dopuszczają odczyt mimo niegotowego katalogu. Rzeczywisty wpis ładowania tylko ACTIVE. Enter objaśnia oczekiwanie bez dispatch; dm_step pomijany do końca Apply, kolejka strzałek zachowana. Formatter menu_entries_format_mode readonly usuwa instrukcje aktywacji/kopiowania. Końcowe bramki pozostają wymagane. Werror/770 celowanych PASS. Użytkownik7 października potwierdził menu przejściowe w97A9/PID50060 po około71s; gotowe menu po około148s, lecz content_unconfirmed dla pinu składu. Nie traktować tego jako pełnego potwierdzenia Apply. Instalacja i zakres aktywacji w STATUS. [Kontrakt](mody-dlc-zastosuj-20261006.md#menu-przejściowe-podczas-zastosuj).

- Ostrzeżenie zestawu, poprawka97A9: playset_warning_message/type1455/global8443EAC, direct record tag1/final1 **w oknie**, reciprocal notification+E10/Controller owner28+58, closedE08=0. PID29264 potwierdził unresolved tag0/null/final0 w przyciskach; najbliższy supplied model rozwiązywany po fizycznym łańcuchu do tego okna (wcześniejszy kontrakt Ghidry3142B40/3140190). Final-null, shadowing, obcy redirect/getter lub cykl odrzucane. Layer **confirmation** — wymaganie windows_layer w A21E było błędne. Save VT65087B8/+10=2B88F40 →2B7B090 zmierzony PID24024/29264; Apply VT6508908/+10=2B88EE0 →2B7AD40 statycznie. Decline VT6508E30/65081D8 →6AC920 no-op. Primary+310/VT657D1B0, wrapper Accept2BA0AD0/Decline2BA0AF0, type/deps1455/kind3/index0, bez managera/extra. Świeży typed modal ma pierwszeństwo przed panelem; OK dwa Entery15s z pinem draftu/stanu, Anuluj bez kontynuacji. Detach sprawdzany na confirmation bez odczytu usuniętej notification; Save14A oznacza zlecenie, Apply nadal wymaga pełnego dap_wait. CanApply nie jest predykatem OK Save. ROWLIST tylko usunięcie nagłówka ze świeżego publicznego TEXT, bez dekodowania tooltipu; opcja ostrzeżeń odczytowa. Kod: dlc_warning_content/activation/controller.inc. [Pomiar, Ghidra/instrukcje i zakres](mody-dlc-ostrzezenie-20261006.md). Końcowe Werror/110 PASS, konto107 wcześniejsze PASS; produkcyjny odczyt/bramki pięciu pozycji97A9 potwierdzone bez calls. Instalacja i NVDA w STATUS.

- Bieżąca weryfikacja7 października: [sonda](../native/dlc_playset_verify_probe.c) porównuje frontendowe wybrane mod entries z backendowym ordered vector+40/count+4C/stride8, tylko w tej samej sesji. Istniejące Ghidra i instrukcje2B7C540/2F041F0 potwierdzają pola. ComposePlaysetIssues2B7D220 łączy źródła70/80 w90; oba puste nie zerują starego agregatu. PID19360: selected=active14, trzy mody i kolejność zgodne, trzy klucze katalogu DLC odpowiadają backendowi, jeden dodatkowy włączony klucz. dap_digest(FALSE) działa. Źródło80 niepuste, powód ostrzeżenia niesklasyfikowany. Nie zastępuje dawnego pinu Apply ani dowodu załadowania każdego zasobu. [Wynik i ograniczenia](mody-dlc-biezaca-zgodnosc-20261007.md).

### Twórcy


- [Wspólny podpis Wstecz](podpisy-przyciskow-wdrozenie-20261024.md): adapter zewnętrznego przycisku, wewnętrznego `back_button` i dedykowanego Textbox w Core BE00. Rzeczywisty podpis służy prezentacji, żądaniu oraz kontroli przed zdarzeniem; zmiana tekstu/tożsamości unieważnia żądanie. Stan, modalność, fokus, picker i ACK zachowują osobne warunki. Dokument pozostaje odrębnym czytnikiem; raport rozdziela pomiar bazowy, instalację i potwierdzenie użytkownika z28 października.
- [credits_content.inc](../native/credits_content.inc): credits_layout_discover()/credits_layout_read(); dokument z pełnego tekstu, osobne wiersze/nagłówki.
- [credits_back.inc](../native/credits_back.inc): credits_snapshot(); rzeczywisty Wstecz współdzieli kontekst z menu. Nie wymagać różnych kontekstów.
- [Pełny odczyt](odczyt-tworcy-20261002.md), [Wstecz](powrot-tworcy-wstecz-20261001.md). Enter/Escape potwierdzone; wzrokowe przyciski przewijania usunięte z prezentacji.

### Osiągnięcia

- [achievements_content.inc](../native/achievements_content.inc): typed źródło/grupy/wiersze/stan zdobycia; [achievements_tree.inc](../native/achievements_tree.inc): własne rozwinięcia i widoczna lista.
- [Odczyt/filtry](osiagniecia-20261002.md), [drzewo](schowek-i-drzewo-osiagniec-20261002.md). Filtr: świeża zmiana modelu/listy; Zamknij: ukryty ten sam obiekt i menu.
- Kilka zachowanych zamkniętych okien po mapie: wymagany jedyny widoczny cel, nie pierwszy wskaźnik w tablicy; [powrót menu](powrot-z-mapy-menu-20261003.md).

## Konto i dokumenty

### Tworzenie konta i legal_docs_viewer

- [create_account_content.inc](../native/create_account_content.inc), [create_account_activation.inc](../native/create_account_activation.inc), [create_account_editor.inc](../native/create_account_editor.inc): typed formularz, setter draftu, standardowe edytory/listy na HWND, opcjonalny marketing, wysłanie tylko po potwierdzeniu.
- [legal_document_content.inc](../native/legal_document_content.inc): legal_layout()/legal_parse(); [legal_document_activation.inc](../native/legal_document_activation.inc): rzeczywiste OK. Legal viewer ma pierwszeństwo modalne.
- [Kontrakty i próby](tworzenie-konta-20261002.md). OK ustawia przeczytanie, nie akceptację; Hide odtwarza nieprzeczytany dokument. Escape nie aktywuje OK. Rejestracja serwerowa nie była próbą użytkownika.

### Logowanie, status konta i modal

- [login_content.inc](../native/login_content.inc): lg_snapshot()/lg_backend_phase(); [login_activation.inc](../native/login_activation.inc), [login_controller.inc](../native/login_controller.inc).
- Ta sama typowana tożsamość LoginView/backend i świeża faza 4 SDK potwierdzają uwierzytelnienie; GUI sprawdzane oddzielnie. Menu: wyłącznie rzeczywisty login_status, bez pobierania e-maila ze schowanego SDK.
- [account_message_content.inc](../native/account_message_content.inc), [account_message_activation.inc](../native/account_message_activation.inc): osobny modal, nie gałąź sukcesu loginu.
- [Logowanie i gałęzie menu](logowanie-20261002.md). Dane prywatne bez payloadów logu; brak automatycznego retry lub obchodzenia modalu.

### Profil społecznościowy

- create_social_profile_window; [social_profile_content.inc](../native/social_profile_content.inc), [social_profile_binding.inc](../native/social_profile_binding.inc), [social_profile_activation.inc](../native/social_profile_activation.inc).
- Edytor/setter zmienia draft; Save/Create może zmienić istniejącą nazwę. Własne żądanie i ProfileApi.phase 7, ukrycie tego samego formularza oraz menu to ACK; sama faza 4 uwierzytelnienia lub Hide nie wystarcza.
- [Model i warunki](profil-spolecznosciowy-20261002.md), [zapis i błąd 60](proba-zapisu-profilu-20261003.md). Sukces potwierdzony w jednej sesji; nie generalizować znaczenia wszystkich kodów i nie ponawiać zapisu dla testu.

## Ustawienia

- [Podpowiedź blokująca nawigację, 7 października](ustawienia-podpowiedz-20261007.md), [settings_tooltip.inc](../native/settings_tooltip.inc): pojedynczy własny tooltip wybranej strony, stack1C0/stride20/count1CC, typed źródło entry1532. Odczyt nie traktuje go jako modalu; jawny aktor HWND usuwa natywnym3136970, potem świeża walidacja i brak dereferencji starego widgetu. Inne popupy pozostają blokujące; instalacja/próba w STATUS.
- [settings_content.inc](../native/settings_content.inc): st_load()/st_value()/st_choices(), typed wartości; [settings_binding.inc](../native/settings_binding.inc): st_button_binding(); [settings_activation.inc](../native/settings_activation.inc): predykaty, formatter i setter na HWND.
- Odrzuć: Restore i HasChanged (2B9C950); zapis/zamknięcie: Apply/Hide, następnie potwierdzenie wartości/grafu i menu. Nie uznawać wywołania zwracającego void za dowód pliku.
- [Trzy obszary i próbka Dźwięku](ustawienia-trzy-obszary-20261003.md), [String/ColorBlind/preset](ustawienia-brakujace-kontrolki-20261003.md), [settings_preset.inc](../native/settings_preset.inc).
- Skala renderowania: wartości modelu 1.0→0.5 odpowiadały edycji 100%→50%; formatter procentów i zapis konfiguracji potwierdzone w [pomiarze zasobów](pomiar-zasobow-mapy-20261004.md). Odczyt zakresu 50–200% i kroku 10% opisuje [raport ustawień](obciazenie-mapy-i-ustawienia-20261004.md).
- **Kwarantanna:** [settings_input_policy.h](../native/settings_input_policy.h), SI_INPUT_ACTIONS_ENABLED=0. Wszystkie remap/capture/profile/filename/undo bez aktywacji; kod historyczny nie jest działającą funkcją.
- [Incydent](../build/reports/settings-input-freeze-50452-20261003.md), [Ghidra Show/StartRemap](../build/reports/settings-input-show-incident-50452-20261003.md). Natywny pusty backup ma tag 0, a znormalizowany brak przypisania −1; wcześniejsza osłona po odmowie blokowała klawiaturę. Nie reaktywować samą korektą tagu.

## Wczytywanie i frontend Nowej gry

### Wczytaj grę

- mainmenu_load/direct_layer, nie placeholder mainmenu_load_window/windows_layer.
- [load_game_content.inc](../native/load_game_content.inc), [load_game_binding.inc](../native/load_game_binding.inc): ld_back_binding(); [load_game_activation.inc](../native/load_game_activation.inc).
- [Pomiar i próba](wczytywanie-gry-20261003.md): brak zapisów, Wstecz i ACK menu. SaveGameItem.Select/LoadLatest rzeczywiście ładują, nie są setterem fokusu. Odczyt zapisów/usuwanie wymagają osobnego etapu.

### Powitanie i rekomendacje

- Anonimowy MainView i SinglePlayerView/Scenario; [new_game_content.inc](../native/new_game_content.inc), [new_game_binding.inc](../native/new_game_binding.inc), [new_game_activation.inc](../native/new_game_activation.inc).
- Rekomendacje: [new_game_recommended_binding.inc](../native/new_game_recommended_binding.inc), [new_game_recommended_activation.inc](../native/new_game_recommended_activation.inc). Wewnętrzny Select/Warp z Widget+38; pełny callback audio +C0, bez użycia karty zewnętrznej.
- [Kontrakty, poprawki i próby](nowa-gra-20261003.md). Przejście po komendzie 6EA może usuwać menu: [new_game_transition.inc](../native/new_game_transition.inc), wąskie oczekiwanie na nowy kontekst, bez retry/szerokiego skanu.
- SelectScenario nie rozpoczyna kampanii; Graj/StartGame i zapisywane od razu skip-preferences mają osobne skutki/potwierdzenia.

## Mapa: lista, geografia, wybór i informacje

### Zasady gry

- [Otwarcie Zestawów po BUSY i pomiar Escape, 20 października](zestawy-admission-20261020.md): dokładny lokalny zamiar SAVE może dokończyć wyłącznie czyste sprawdzenie w pierwotnych 300 ms, po czym wysłać jedną akcję. Nowy klawisz lub zmiana celu unieważniają zamiar. MRK nie znalazł odbiorcy Escape w GUI registry. MRG mierzył context+1D8, lecz późniejsza Ghidra potwierdziła listę tooltipów, nie globalnych odbiorców klawiatury. Droga close_window nadal wymaga kontraktu. Stan kompilacji i instalacji w STATUS.
- [CUIActionMessagePopup i brakujący kontrakt Anuluj](potwierdzenie-anuluj-kontrakt-20261020.md): rozpoznanie typu/modelu/backlinków oraz ujemny pomiar bieżącego root przy block0. Brak dodatniego runtime popupu i bindera OnDecline; nie podłączono aktora ani nie omijano blokady.

- [Stabilizacja76DA,20 października](stabilizacja-lobby-tooltipy-20261020.md): BFA0 pure-read300ms i MRW Pick oraz nowe prywatne próbki bezpośrednio przy Mode117, exact tag0/TLS/global/D0, osobne final2/UNKNOWN. Mode/getter/TLSinit nie są ponawiane ani omijane. Numeryczna pierwsza klauzula popupstage6 korzysta wyłącznie z istniejących odczytów. Core Werror/5909 PASS; instalacja/NVDA w STATUS. Edycja zestawów nadal wymaga stabilnego powrotu i osobnych kontraktów mutacji.
- [Powrót z Zestawów, 20 października](zasady-zestawy-powrot-20261020.md): świeża sesja16276/6C7C,15 odmów root Pick przed Mode. Bounded RPM ReturnV1 potwierdził pełne źródło i NAV_BACK około4ms oraz odrębny context-update BUSY. Przygotowane dokończenie samego odczytu do pierwotnych300ms i numeryczny latch jednego istniejącego Pick, bez nowych callów, odczytów gry lub zmiany guardów. Sprawdzenia i instalacja w STATUS; nie uznawać tego za naprawiony natywny powrót.
- [Odczyt i nawigacja Zestawów19 października](zasady-zestawy-odczyt-20261019.md): jeden scoped reader title/jednego membera, prywatna mowa, trzy obszary i osobny Powrót. Pełne source-before/after/final2; Escape pomija treść, zachowuje guardy aktora. DLL6C7C/reader468/controller392/source1038 PASS; edycja i zapis niepodłączone, instalacja/NVDA w STATUS.
- [Escape i natywne Mode, 19 października](zasady-escape-mode-20261019.md): dziesięć CLOSE117 na91C9 odmówiło dopiero przy obu Mode FALSE; kolejny dispatch nie jest dedykowanym ACK. ABI i podklasa tag0 są potwierdzone, wartości TLS/global/D0 podczas odmowy pozostają nieznane. Poprawka warstw Zestawów nie rozwiązuje tej odrębnej bramki; bez obejścia lub automatycznego ponawiania.
- [Enter Ustawień panelu19 października](zasady-panel-enter-20261019.md): odrębny lokalny pin15s zaczyna się przed RPC mowy, po pełnym admission300ms. Przyjęta zapowiedź nie przepada od samego kosztu RPC; drugi Enter nadal pełny fresh300ms i niezmieniony aktor HWND. PanelEnter BUSY/source/TTL oraz mismatch istniejącego pinu odmawiają bez rearm lub replay; czysty odczyt pozostaje osobny. Kod przygotowany, sprawdzenia i instalacja w STATUS. Warianty trudności naE136 potwierdzone; Ironman zmienia stan, lecz UI nieprzewidywalny; otwarcie zestawów odmówiło przed nowym tokenem.
- [Globalna bramka Entera i poll18 października](zasady-enter-bramka-20261018.md): snapshot reasonbits/mode/age/injected pod input_lock, tylko numeric log na workerze; ownedRules/mode0,12 po notice przechodzi normalny pełny poll bez replay. Mgr ma jedną pure-BUSY serię10ms do pierwotnych300ms, bez renew inputgate lub potwierdzenia. RPM39/final2: frame/updateBUSY, spójny binder obu kierunków; nie dowodzi native admission/historycznej przyczyny. Wspólny E136/Core Werror/3suites2880 PASS, stan instalacji/NVDA w STATUS.
- [Pusty wybór i wejście do Zasad18 października](wybor-kraju-i-puste-zasady-20261018.md): w `map_rules_activation.inc` dokładny pusty pin provider=0/fullref=FFFFFFFF/country=0, bez zgody na mieszane tuple; identyczność nadal wymagana w handlerze, ACK i close. `mp_rules_open_pick_surface_ready_extra` dopuszcza znany popup wiersza wyłącznie dla otwarcia CLOSED do pełnego NativePick special0/rootexact, blocked/mode, freshness/repeat i event12/13. Read/edit/OPEN ACK/close nie dziedziczą wyjątku. V3 EFE6: źródło 1714/locale final2, dwie spójne rundy i jedna odrzucona reason6; exact empty/SP=1, ówczesne mgr_selection=0, CLOSED/binder=1/disabled=0. Zbudowany [AEFF853F24E0](../build/reports/lobby-selection-rules-artifact-AEFF853F24E0-20261018.md): Rules activation174/read-scope64 PASS. Natywne otwarcie/picker/event oraz NVDA nadal niepotwierdzone; stan instalacji i prób w STATUS.
- [Aktywne ustawienia18 października](zasady-aktywne-ustawienia-kontrakty-20261018.md) i [osobne okno zestawów](zasady-presety-kontrakty-20261018.md): Ironman/reset przez pełne zdarzenia, model wszystkich reguł i borrowed default getter HWND; własny ściśle rozpoznany preset modal i ACK open/return. Nazwa/zapis/usuwanie i dropdown mają osobne brakujące kontrakty. Przygotowanie i instalacja w STATUS; nie uznawać samych fixtures za runtime/NVDA.
- [Ukryta stopka zestawów19 października](zasady-presety-kontrakty-20261018.md#odmowa-ukrytej-stopki--19-października): MRW layout dopuszcza maskę8 tylko w trzech footerach przy shown0 i typed preset root18; aktywny wariant, bindery/surface i fokus bez zmian. V41b powtórzył odmowę105/node12/raw8; diagnostyczny wariant przeszedł trzy pełne źródła/final2, bez akcji lub proof historycznego żądania. TNC/double layout/full raw flags/final2 zachowane; samo hidden metadata nie uprawnia do aktywacji. Sprawdzenia i instalacja w STATUS.
- [Audyt edycji19 października](zasady-presety-kontrakty-20261018.md#audyt-blokad-edycji--19-października): editor nie jest includowany/wywoływany, actor tylkoOPEN/CLOSE, ACK niezmienionego katalogu. PE/Capstone i nowa Ghidra zamknęły leafE72A70 span16hex: callee8, signed10+base148, payload18 wRDX. Ghidra pomija RDX przy indirectjump; nie używać jej odzyskanego prototypu jako ABI. Żywe pola adaptera, aktualizacja draftu i odrębne ACK wyboru/zapisu/usuwania niepotwierdzone. Bez edycji gry i nowej funkcji do próby.
- [Pierwsze aktywne obserwacje19 października](zasady-presety-kontrakty-20261018.md#aktywne-okno--pierwsza-obserwacja-19-października): użytkownik otworzył, log23 dispatch bezACK; V43 partialshown1/path→odmowa106activeMap, coherent0/final2niezaszło, brak pól edytora. Nie traktować reason5 jako konkretnej przyczyny lub braku modala. Przygotowany split nie rozszerza source ani uprawnień.
- [Pełny odczyt i klawiatura MRW19 października](zasady-presety-kontrakty-20261018.md#klawiatura-a-hover110--kontrakt-powierzchni): V43b wykazał exacthidden1/count1 bez presetu; V43c po korekcie źródła ma3fullsource/2metadatafinal2. Context110 to hover, nie focus/topwindow;91C9 usuwa lokalną zależność MRW od hover, z pełnym świeżym modalcontent i niezmienionym natywnym NativePick/Mode/blocked. Core/source943/actor118 PASS, bez runtimeCLOSE/NVDA; instalacja w STATUS. Edited adapter3163520 ma receiverEditor, backend draftu nadal niezamknięty.
- [Próba91C9/start45](zasady-presety-kontrakty-20261018.md#91c9-start45--otwarcie-i-odmowa-powrotu): źródło3/metadata2/final2, actualsurface0 i Closeenabled1; jeden Escape odmówił przed nowym dispatch. Konkretny warunek surface ustalił następnie splitV45b, bez ponawiania akcji. Changed32BEB70 tylko ustawia flagę; edited3163520/editor to captured-expression evaluator, bez potwierdzenia aktualizacji draftu. Odczyt bez nazwy/payloadu/nativecalls.
- [Osobne warstwy i917B](zasady-presety-kontrakty-20261018.md#v45c-i-gotowa917b--pozostałe-warunki-przechodzą): V45b zamknął błędną równość RulesView.layer/LobbyProof.layer, root/context wspólne. Korekta tylko tej klauzuli, realna fixture dwóch poddrzew; Core/source1038/actor118 PASS. V45c poprawionego helpera:1 pełna para metadanych/final2, actual/split surface1 i dalsze guardy1. Nadal loaded91C9; bez nowej aktywacji/NVDA. Powrót awaryjny użytkownika działał, nie jest próbą917B.

- [Pierwszy klawisz przy zewnętrznym BUSY18 października](zasady-gry-pierwszy-klawisz-busy-20261018.md): mre_ui_view_busy przejmuje także nieuzbrojony czysty odczyt, z oryginalnym tick/gen/pinami i wait10 ms; no-key nie odnawia300 ms. Native action/potwierdzenie i pending/ACK nie zachowują klawisza. RuntimeD0C4: pełne czyste analogie state/item/panel3,4–7,0 ms, częsty update/frameBUSY; bez proof fokusu/ticketa/NVDA. Pierwsze wejście stage2/view4 przed post, dokładna bramka nieznana; request bez zmian. Core Werror/controller1127/nav1002 PASS; wspólny1E9D zawiera też poprawkę rodzica CHILD. Instalacja i ocena w STATUS. Rzeczywista nazwa page2: Dodatkowe.
- [Zasady gry — wejście i powrót](zasady-gry-punkt-wejscia-20261014.md): [binder](../native/map_rules_binding.inc) rozpoznaje Rules sibling1 i close[17,1], pełne zdarzenia i tab/GameRules. [Widok](../native/map_rules_view.inc): app+558, controller641E1F8/641E638, window+28, supplied primary/type83529A8, reciprocal path/idle canvas/Vars. Ghidra1E33010/1E36450/1E333E0; ciała tylko TEMP. [Aktor](../native/map_rules_activation.inc) zachowuje kraj/provider/fullref i family serial przez powrót; [kontroler](../native/map_rules_controller.inc) ma osobny ACK oraz pojedynczą próbę mowy. Wejście/powrót potwierdzone przez użytkownika naF853.
- [Zasady — pierwotny kontrakt odczytu i zmiany, 14 października](zasady-gry-odczyt-i-zmiana-20261014.md): [content](../native/map_rules_content.inc), [publiczna zmienna strony](../native/map_rules_page.inc), [binder](../native/map_rules_controls_binding.inc), [aktor](../native/map_rules_edit_activation.inc), [UI](../native/map_rules_edit_controller.inc). Model+58/vector16, dokładny supplied member{rule,setting}, choices+30/count+3C; Prev1E34510/Next1E344B0 i Apply6F36F0 w pełnym onclick310. Zakładki Set35424E0 i getter systemu35423C0; singleton845D300/stride40 z Ghidry353BFA0/353BC50/EDF6D0/6B3E30. Nie wywołujemy setterów bezpośrednio. Odczyt10 reguł/bindery20 i trzy zakładki potwierdzone sondą14 października; edit controller464/actor88/navigation816 PASS. To dowody historycznego etapu7FC2; nowszy zakres panelu i odczytu15 października wskazano poniżej, aktualną instalację/NVDA w STATUS.

- [Wszystkie zakładki i ustawienia panelu15 października](zasady-gry-wszystkie-zakladki-i-panel-20261015.md): mrc_plain używa istniejącego parsera tooltipów dla publicznych TEXT; odczytowo14/14 Historycznych, rich DISEASE/SITUATION i komplet bindów. map_rules_panel.inc: sześć pozycji oraz presets controller+80/stride8, index+C0, prywatne CUTF8String+8 po deref elementu. Ghidra register/model/name complete=true i niezależne instrukcje; runtime32092 panel6/presets0/selected-1, scope2, bez nativecalls/nazw w logach. Mre ma osobny scoped reader, cztery obszary i tryb klawiatury12; dodatkowe pozycje odczytowe. Core Werror/panel39/controller883/actor88/nav822 PASS. Instalacja/ocena NVDA w STATUS.
- [Dokończenie czystego odczytu Zasad](tooltipy-przodkowie-i-odczyt-zasad-20261015.md): BUSY strzałki/Tab/opisu zachowuje zamiar do pierwotnych300 ms, pins pozycji/strony/pause generation, state2 i pełny świeży item przy każdym przebiegu, termin także po read. Nowy klawisz zastępuje odczyt, worker10 ms podczas oczekiwania. Native request/potwierdzenie nie jest wznawiane; queued drugi Enter odrzucony przed anulowaniem kierunku. Controller804/nav816 PASS to etap85E7 bez instalacji, włączony później doD0C4. Instalacja i NVDA w STATUS.
- [Stabilność Zasad,15 października](zasady-gry-stabilnosc-odczytu-20261015.md): mgr_state_read_sample i mre_item/document_read_pair w czystych scope z dwoma finalnymi odczytami. Frame/update6→BUSY, inne mutacje odmawiają; partial zero, capacity-only pełny czytnik od nowa. Właściciel BUSY zachowuje pierwotny lease300 ms bez odnawiania i anuluje potwierdzenie; queued key300 ms odrzucany. Strzałka/Tab BUSY bez mowy i zmiany pozycji; fresh state2 i pełny item przed odczytem/akcją. Runtime11988 root8693→3065 µs/identyczne bajty, scope64/controller595/actor88/nav816 PASS. F9F9/NVDA w STATUS.

### Otwarcie listy i pełne źródło

- GameLobby → LobbyView, Vars(tab,country_list) i ścisła kontrola sortowania i źródła. [map_binding.inc](../native/map_binding.inc), [map_activation.inc](../native/map_activation.inc), [map_vars.inc](../native/map_vars.inc).
- [Jawne wyjście z Listy i blokada oferty Alt+T](tooltipy-brak-oferty-20261018.md): [map_list_close.inc](../native/map_list_close.inc) jest oddzielną rodziną entry105/map_list_close_action. Admission/HWND zachowują exact OPEN/header/full event HideRules/HideMods/Vars, tick/gen i NativePick/blocked/Mode. Poprawka ECFF: `mpl_close_confirmed` wymaga fresh CLOSED/Varsfalse, owner/list i pierwotnego kraju oraz strictBack/List; dawny OPEN header nie jest warunkiem powrotu. `mpl_closed_ready` daje lokalny AlreadyClosed bez eventu. Handoff używa całego nowego źródła z mpcf_open, unieważnia stare nazwy/filtr/panel i powtarza końcowy proof/gen/pierwotne8s przed commit. V38 na6ABA potwierdził CLOSED, header4028 i pełny source1714/final2. Użytkownik na ECFF/start39 potwierdził Lista→wybór Anglii→Tab do zakładek i otwarcie rodzica przez Alt+T; dziecko Tab→Enter daje timeout, etap wymaga logów. Naming pending odmawia bez replay, tooltip strict bez rozszerzenia. Instalacja w STATUS.
- [map_country_content.inc](../native/map_country_content.inc): mp_country_source_header_read()/mp_country_member_read(); [map_country_catalogue.inc](../native/map_country_catalogue.inc).
- [Nagłówek Anglii i format nazwy](tooltipy-brak-oferty-20261018.md#nagłówek-i-odmowy-w-bieżącej-sesji): HeaderV1/final2 rozdziela poprawne nieopisane+N i parser odmowy władcy. Exact resource-backed ścieżka nadmiaru vassalizing otrzymuje etykietę; `map_country_public_text` i `tooltip_document` dodają tylko style regnal_name/lastname/suffix_name. Metadane linku, resolver i prywatne pola bez rozszerzenia. Sam pure parser PASS nie potwierdza odsłuchu lub tooltipu dziecka.
- [Podpowiedź wiersza blokująca listę18 października](lista-krajow-podpowiedz-blokujaca-20261018.md): [map_list_popup.inc](../native/map_list_popup.inc) potwierdza naturalny popup przez origin TEXT, cache/redirect, fizyczną ścieżkę do bieżącej widocznej Listy i typowaną pełną referencję Country. To dowód fizycznego wiersza, nie członkostwa w logicznym źródle; konsument osobno sprawdza header/member. `mp_read_surface_ready[_extra]` dopuszcza ten wariant dla nawigacji Map, odczytów MPC/MCO i lokalnego `mls_read_snapshot`; pozostałe bramki powierzchni pozostają wymagane. READ sam nie uprawnia do akcji. MPC/MCO zerują ready przed pierwszą bramką i ponawiają pełny READ proof przed publikacją. Etap READ nie usuwa popupa ani nie uznaje go za przezroczysty. Odczytowa sonda V3: dwie zgodne próbki z final2, READ1/strict0 w sesji5860; to nie próba NVDA. Odrębne późniejsze preconditions MLS/Rules oraz Select z AEFF opisano osobno; globalny strict i tooltip engine nie dostają tego wyjątku. Stan instalacji w STATUS.
- [Pierwszy graf](mapa-wyboru-kraju-20261003.md), [lista/drzewo](lista-i-drzewo-krajow-20261003.md), [implementacja](drzewo-krajow-implementacja-20261003.md). Źródło nie jest liczbą wizualnych wierszy; count=0 nie pozwala pominąć sprawdzenia powiązań.
- [Epizod mowy Map i filtra72E8](sortowanie-filtry-odczyt-busy-20261018.md#ocena-nvda-i-poprawka-mowy72e8): osobny stan przygotowania na begin, niezależny od elementu/READY. `MpReadNotice` w map_controller planuje tylko mowę: ciągła odmowa500ms przed ostrzeżeniem, ciągła gotowość500ms tego samego ownera przed rearm. Pierwsza odmowa nadal wyłącza wejście i potwierdzenie; ani timer, ani latch nie zastępują READ proof lub strict aktora. Bez nowego ABI. Ocena NVDA i instalacja w STATUS.

### Geografia, nazwy i cache drzewa

- [Sortowanie przy tooltipie wiersza](sortowanie-podpowiedz-wiersza-20261018.md): historyczny zakres kandydata A42E to tylko MLS i mowa, bez zmiany Select. `mp_sort_pick_surface_ready_extra` ma jedynego odbiorcę `mls_surface`: precondition request/menu_state/ACK/refresh zachowuje modal/focus/capture/source gates i pełny NativePick special/root, blocked/mode, freshness/repeat oraz event12/13. Popup nie jest przezroczysty; zasłonięty cel odmawia. Globalny strict bez zmian, nowsze Rules/Select są odrębnymi wariantami. Runtime V2 potwierdził granicę READ/strict, fixtures nie wykonywały rzeczywistego pickera/eventu. Instalacja i próba w STATUS.

- [Płaska lista18 października](plaska-lista-krajow-20261018.md): rzeczywisty native array order, osobny tryb MPC_READ_FLAT bez geografii; leniwe bloki16 i własny scope final2 przy otwarciu. Drzewo pozostaje lokalną alternatywą. Przed nazwą/wyborem exact member/fullref+locale; benchmark źródła oddzielony od czasu mowy/NVDA i historycznego drzewa.
- [Natywne sortowanie](plaska-lista-krajow-20261018.md#sortowanie): pięć publicznych przycisków, sześć rzeczywistych definicji (V4 final2), membership zamiast założenia kolejności. Pełny lewy event SortKey.Sort; prawy ToggleAll nie jest wykonywany. ACK klucza/kierunku/dirty0, cały ten sam zbiór krajów i wybrany kraj; cache unieważniony od accepted post, źródło odczytane od nowa, pozycja przez pełny ref. Deadline i środowisko także po refresh. Kierunek1=malejąco potwierdzony Ghidrą A19950. Fixtures nie zastępują próby natywnej/NVDA; instalacja w STATUS.
- [Lokalne filtry geograficzne](plaska-lista-krajow-20261018.md#filtry-geograficzne), [map_country_filter.inc](../native/map_country_filter.inc): ten sam model stolicy/subkontynentu/kontynentu i GROUPS HWND, bez nowego ABI. Default NULL/ALL bez geografii; jawny build partiami16 i końcowa pełna walidacja, jeden termin15s. Projekcja ordinal→native index nie zmienia source ani Select. Po sortowaniu pełne member/ref-remap i dwa przejścia geografii w małych scope, pierwotny deadline8s. Kryterium nie znika po odmowie; pending etykiet ma osobny serial/drain. Stan przygotowania i instalacji w STATUS.
- [Chwilowo zajęty odczyt MLS](sortowanie-filtry-odczyt-busy-20261018.md), [klasyfikator READ](../native/map_lobby_sort_read_scope.inc): UNCONFIRMED/BUSY/READY wyłącznie dla lokalnego odczytu. BUSY oznacza jawne update8 albo finalną zmianę dokładnych pól context+168/1 lub context+4C4/2; cała próbka jest usuwana. Źródło, model, binding, locale, pojemność scope i utrata środowiska nie są BUSY. Strict snapshot, aktor i ACK zachowują dotychczasową odmowę; klasyfikator nie ponawia akcji. Runtime V2: pełny katalog i ponowna walidacja1714 krajów/22 grupy,88 przejściowych BUSY w10297ms; bez etykiet, getterów, UI i NVDA. Stan kontrolera i instalacji w STATUS.

- [map_country_geography.inc](../native/map_country_geography.inc), [map_country_names.inc](../native/map_country_names.inc), [map_country_tree.inc](../native/map_country_tree.inc), [map_country_locale.inc](../native/map_country_locale.inc).
- Stolica → lokacja → rzeczywisty kontynent/podkontynent; [kontrakt geografii](drzewo-krajow-geografia-20261003.md). Pole `country_count` grupy to liczba krajów, nie bezpośrednich dzieci.
- Kontynent/podkontynent zwykły slot +88: 4B61E70/4B62AA0. Slot +78 zwraca wrapper TOOLTIP, nie właściwy tekst grupy. [Poprawka nazw](odmowa-drzewa-nazwy-kontynentow-20261004.md).
- Nazwy ładowane po rozwinięciu podgrupy, małe partie HWND, cleanup, locale/source/geografia przed/po: [kontrakt](lazy-nazwy-lokalizacja-20261004.md). Aktualność stempla nie upoważnia do dawnego tekstu przy odmowie.
- [Odmowa po wyborze](odmowa-drzewa-po-wyborze-20261004.md): odczytowe ograniczone ponowienie tej samej tożsamości/źródła, bez ponowienia akcji. Cztery obszary zachowują pozycje.

### Wybór kraju: Country.SetLobbyCountry

- [Osobny guarded Clear przed Select — AEFF](wybor-kraju-i-puste-zasady-20261018.md): dokładnie jeden typowany popup wiersza, immutable pin źródła/cache/redirect/ścieżki, unique cached-source membership i świeży exact member. Worker odmawia przy aktywnym UI/issued/publikacji; nie czyta HWND ledgerów i nie uznaje issued za własność. HWND potwierdza idle transportów TT, brak quarantine/niedokończonych ledgerów oraz ACT_EXECUTING identycznego requestu. Dopiero wtedy native3136970 void(context) dokładnie raz, następnie cały strict target/before od nowa w pierwotnym deadline; bez starego widgetu, replay wyboru lub ACK z Clear. ACK nadal wymaga żądanego Country w świeżym modelu. Catch samego Clear ustawia tylko activation_disabled/ttn_native_disabled/tt_transport_disabled; bez resetu lub TT cleanup. Ghidra3136970:14B/323D580:5F1 i niezależne [instrukcje Clear](../build/reports/settings-tooltip-clear-instructions-20261007.txt), surowe ciała tylko TEMP. [Artefakt AEFF](../build/reports/lobby-selection-rules-artifact-AEFF853F24E0-20261018.md) i [pełny JSON](../build/reports/lobby-selection-rules-artifact-AEFF853F24E0-20261018.json): Core Werror, surface728, Select254, actual-Core nav/guard1208 PASS. Rules174/read-scope64 wskazano wyżej. Native Clear/picker/event i NVDA niepotwierdzone; stan instalacji i prób w STATUS.
- [map_country_select.inc](../native/map_country_select.inc): mpcs_identity()/mpcs_selection_read()/mpcs_selection_matches(). Predykat 3855430 (BOOL8 w AL); select 724AF0: void(CCountry*) na HWND, najwyżej jedno wywołanie.
- Selected provider: PTR[PTR[global 7601780]+108]+21DF8; rzeczywisty CCountryManager VT 65FBB28, resolver 38AA340 → 7453B0, DB 83B3E58. Pełna referencja DWORD z generation; 0 jest legalne, UINTMAX nieprawidłowe. Nie używać błędnego wrappera CCountry ani awaryjnej bazy.
- Typowany świat CMapGraphics, world+20B8/byte45 oraz pełne sprawdzenie source/member/model/provider, fokusu i modalności przed wyborem; samo źródło nie dowodzi grywalności.
- ACK: LobbyView+68/+70 → świeży slot bazy → dokładnie żądany Country tej sesji; void nie jest sukcesem. [Ghidra, korekta providera i runtime](wybor-kraju-z-drzewa-20261004.md).

### Pięć zakładek i semantyka tekstu

- [Źródła tooltipów Dyplomacji](dyplomacja-zrodla-tooltipow-20261019.md): V45 potwierdza15 źródeł non-button, V45c15/15 unique member i zgodny indeks, dwie próbki/final2. Trzy skalarne reprezentacje modeli, GameLobby+90/+108 oraz RelationType+50, bez getterów lub scratch Country. Osadzony MpdItemProof, osobne MPP/TTM owner i [ROOT noAction](tooltipy-zrodla-kontenery-20261019.md) są w6C7C: Core Werror i6708 PASS. Odczyt body/NVDA pozostaje niepotwierdzony; instalacja w najwyższym STATUS.
- [Szybszy odczyt14 października](zakladki-kraju-szybszy-odczyt-20261014.md): jeden zakres zależności dla pełnego dokumentu/pozycji/podpisu, dwie końcowe kontrole żywej pamięci. W porównawczej sondzie321→37 ms,150→9 ms,134→8 ms, identyczne wyniki. Duży dokument ponad limitem optymalizacji korzysta z dawnego pełnego czytnika od nowa; mutacja odmawia. [Wrappery](../native/map_country_panel_read_scope.inc), parser324/scope109/dependency366/navigation816 PASS; NVDA po instalacji niepotwierdzone.
- [map_country_tab_binding.inc](../native/map_country_tab_binding.inc), [map_country_tab_activation.inc](../native/map_country_tab_activation.inc), [map_country_panel.inc](../native/map_country_panel.inc), [map_workspace.inc](../native/map_workspace.inc).
- GameLobby+8 DWORD: Podsumowanie/Dyplomacja/Kraj/Zawartość/Opis = 0/3/4/1/2. Osobne Vars(tab,country_list); nie mylić ich ze stroną informacji.
- ACK: żądana strona, właściwy widoczny panel, ten sam country/provider/fullref/source/locale. [Cztery obszary i Ghidra](mapa-cztery-obszary-20261004.md).
- [Nazwy i scalone podpisy](tresci-zakladek-kraju-i-czas-drzewa-20261004.md), [Kraj/lokalizacja](panel-kraju-semantyka-pol-20261004.md). Bez body tooltipów; liczby wymagają ustalonego kontekstu. Nie poprawiać „Grec”/„Osmańskiekie” parserem.

### Podsumowanie: odczytowe liczniki

- [Szybsze przygotowanie14 października](podsumowanie-szybsze-przygotowanie-licznikow-20261014.md): katalog341→17 ms i pełny current167→8 ms w jednej odczytowej sondzie; wszystkie16/16 bieżące. [Scope](../native/map_overview_read_scope.inc) kończy się przed każdym GetConcept/GetName/free; native checks, ABI, limit4/25 ms i transport bez zmian. Czytnik175/actor227/workspace1106/navigation816 PASS; czas całej sekwencji/NVDA wymaga próby DLL.
- [map_overview_categories.inc](../native/map_overview_categories.inc): mco_snapshot()/mco_entry_current()/mco_name_hwnd(); [map_overview_activation.inc](../native/map_overview_activation.inc).
- UniqueContentTypeCategory.GetConcept leaf 1573D10 i zwykła nazwa concept (CB97B0). Concept.GetName (4903EF0) dodaje wrapper TOOLTIP. Pustej kategorii nie dereferencjonować; zakres Item tag 0–21, szczególne payloady, typed concept/vbtable i cleanup wymagają pełnego kontraktu.
- [Ghidra/ABI/źródło/liczniki](podsumowanie-kategorie-kontrakt-20261004.md), [odmowy i cache](odmowy-licznikow-i-kategorii-20261004.md), [późniejsze ograniczenia 2D27](nazwy-kategorii-i-przerwanie-odczytu-20261004.md).
- ACK/cache wymaga source/country/locale i zgodnego widocznego licznika; id 114/MCO-read ma wąski wyjątek modyfikatorów, nie ogólne zezwolenie innym aktorom. Liczniki nie rozwijają kategorii.

### Zawartość: rozwijanie i publiczne dzieci

- [map_content_category_binding.inc](../native/map_content_category_binding.inc), [map_content_category_surface.inc](../native/map_content_category_surface.inc), [map_content_category_activation.inc](../native/map_content_category_activation.inc), [map_country_public_text.inc](../native/map_country_public_text.inc).
- GameLobby.Vars.SetOrToggle('category', UniqueContentCategory.GetName), rzeczywisty card_header_button_01. ACK wymaga Vars/category, obu strzałek/listy i niezmienionej tożsamości, nie tylko liczby dzieci.
- Po zwinięciu lista GUI może mieć 0 dzieci albo zachować dokładnie `model.count` ukrytych dzieci; nie publikować ich jako widocznych. Lista częściowa, z nadmiarem wpisów lub innym stanem powoduje odmowę. Pełna walidacja wpisu przed/po publicznym tekstem.
- [Pierwszy kontrakt/Ghidra](zawartosc-kategorie-kontrakt-20261004.md), [odmowy/transport/cache](odmowy-licznikow-i-kategorii-20261004.md), [odczyt nazw](nieodczytane-nazwy-kategorii-20261004.md), [wspólna weryfikacja 164F](wspolna-weryfikacja-zawartosci-20261004.md).
- GetName (1572AC0) → formatter 15976A0 używa wariantu Item+18; tag −1 jest krytycznym błędem. Zbadano 15 formatów; trzy wirtualne ścieżki obejmujące siedem tagów nie mają pełnej ścieżki nazw. Katalog zwiniętych modeli nie jest odczytem wszystkich ukrytych nazw ani zgodą na ich dowolne natywne wywołanie.

### Przyciski mapy, Graj i powrót

- [map_start_binding.inc](../native/map_start_binding.inc), [map_start_activation.inc](../native/map_start_activation.inc): pełne HideRules/HideMods/Vars.Clear('tab')/ControlSelected/Ready, nie samo Ready.
- SP wymaga GameIsMultiplayer=0/Wait=0 i właściwego backlinku GameLobby→LobbyView. Wymagane drugie potwierdzenie; kampania nie była uruchamiana w próbach dostępności.
- [Kontrakt przycisków](mapa-cztery-obszary-20261004.md), [powrót menu](powrot-z-mapy-menu-20261003.md). Gotowość lobby lub dispatch nie dowodzą załadowanej kampanii; modal powrotu jest odrębnym celem.

## Tooltipy — panel i wspólny silnik

- [Blokada po wyborze kraju w sesji60/542F](tooltipy-escape-zasady-20261020.md#sesja60--blokada-po-wyborze-kraju): kraj wybrany/confirmed1, następnie surface6/clause16 origin!=0. Odczytowy pomiar2 coherent/final2 wskazuje publiczny CharacterTooltip/Container656D6E8, source TEXT i21 przodków do ownera poza Listą, bez definition/cache/redirectu znanego row-popupu. Nie jest to historyczna clause22 ani odmowa nowego ScrollVBox. Zmiana fokusu nie pomogła. Bez nowego dopuszczenia powierzchni lub akcji; wymagany kontrakt nowej rodziny. Raporty/hash i stan fazy u właściciela/STATUS.

- [ScrollVBox po sesji59](tooltipy-escape-zasady-20261020.md#przygotowanie-po-sesji59--przewijany-vbox): exact VT630CA38/applyDB2240:2E9, pełna Ghidra i instrukcje potwierdzają delegację unchanged-this do VBoxE10470. Własne32C/32D/3EB/615 stampują zastosowane414/418,35B borrowed408 bez pointee/evaluatorów/callbacków; tylko WIDGET. Dziedziczone3310/3A2F używają VBox3B0/3E0/400. PRE/POST/hidden/current i final2 bez rozszerzenia uprawnień. Audyt klas nie jest whitelistą RTTI. Sprawdzenia, instalacja i NVDA w STATUS.

- [Po sesji58: zależności ID list](tooltipy-escape-zasady-20261020.md#przygotowanie-po-sesji58--zależności-id-list): reprodukcja8192/reason2/PRE_READ/OWN_ID_READ na własnych dużych listach. Opt-in pakowanie uint64 o stride48 zachowuje wszystkie ID i oba świeże final2, bez przerw/payloadu lub zmiany czasu. Stride jest częścią klucza RDS; wszyscy dotychczasowi czytelnicy pozostają stride0. Jedyny nowy odbiorca: natural SYNC → TnpOps/TnfOps → runtime. Pierwotny scope sample zachowuje failure RDS przed cleanup. K-READ/K-TOOLTIP/K-HWND; stan sprawdzeń, instalacji i NVDA w STATUS.

- [Po sesji57: ruch i relokacja list](tooltipy-escape-zasady-20261020.md#przygotowanie-po-sesji57--ruch-panelu-i-relokacja-list): czyste klawisze panelu MAP korzystają z tymczasowego stosu/read_once/final2, jeden proof, maksymalnie dwie zapowiedzi poza zakresem; Open/Escape i Enter odnośnika zachowują odrębne kontrakty. Osobny intent/profil klawisza od kolejki do callback0, bez pożyczania pomiarów providera. Synchronizacja kwalifikuje wyłącznie zachowaną pozycję/unikalne ID/pełną trasę własnego wpisu po potwierdzonym wzroście tablicy; ordinary callback/snapshot bez nowego dopuszczenia. Istniejąca pełna Ghidra Add/Remove i instrukcje relokacji, jedna epoka/dwie nowe pary, bez drugiego bind/Show lub odnowienia terminu. K-TOOLTIP/K-READ/K-HWND/K-SPEECH; odbiorcy kontroler MAP i natural SYNC/ARM. Stan testów, instalacji i NVDA w STATUS.

- [Po sesji56: publikacja i model bloków](tooltipy-escape-zasady-20261020.md#przygotowanie-po-sesji56--publikacja-i-wspólny-model-bloków): `tooltip_child_read_scope.inc` obejmuje także preflight i completion korzenia/dziecka jednym odczytem na tymczasowym stosie, final2 przed commit, trzy prywatne zapowiedzi poza RDS. BUSY zachowuje ticket; kontrola HWND/terminu również przy końcu zakresu. K-TOOLTIP/K-READ/K-SPEECH. Pełna Ghidra/instrukcje powiązały SBlockList75EE0E8/EB3120 z dynamiczną rejestracją typu; wspólny pasywny reader exact TitleDesc/BlockList, bez pointee/getterów/RTTI admission. Odbiorcy PRE/POST/hidden/current, TPdxRef osobno. Wyniki techniczne, instalacja i NVDA w STATUS.

- [Ocena WH40KRTAccess,21 października](ocena-rtaccess-tooltipy-20261021.md): przegląd przypiętego kodu fabryki widoków, dokumentu i odroczonych zagnieżdżeń; MIT, bez przejęcia implementacji. K-TOOLTIP/K-MODEL/K-HWND/K-READ/K-BUSY/K-SPEECH: porównanie wspólnych warunków, nie nowy kontrakt natywny. EU5 już ma silnik oraz stos; w sesji56 osobno model399 dziecka i TIMEOUT publikacji poprawnego dokumentu kategorii. Wskazano kierunek analizy kosztu publikacji i wspólnej rodziny modeli, bez nowych testów/runtime, zmiany dopuszczeń lub klawiszy.

- [F27D: oczekiwanie synchronizacji i rodzina kontenerów](tooltipy-escape-zasady-20261020.md#przygotowanie-po-sesji55--f27d): podwójny wąski hint własnego pending Remove pomija pełne źródło wyłącznie podczas oczekiwania, bez uprawnienia Add/ARM. Następny postęp wymaga pełnej drogi; pierwotne terminy/abort obowiązują. Wersjonowane liczniki przypięte do serialu. Potwierdzone pełną Ghidrą/instrukcjami osobne układy3310/3A2F dla exact VBox/HBox i UberWidget, bez setterów/evaluatorów lub RTTI whitelist. K-TOOLTIP/K-READ/K-BUSY; odbiorcy provider REGISTER/SYNC i natural PRE/POST/hidden/current. Techniczne12785 PASS, runtime/NVDA nowych ścieżek niepotwierdzone.

- [DF4E: przygotowanie dziecka i zastosowana tekstura](tooltipy-escape-zasady-20261020.md#przygotowanie-po-sesji54--21-października): jeden tymczasowy Enter MAP na HWND w read_once/final2, także rodzic LEGACY. Mowa i post poza zakresem, fresh source/link/actor po drain. Nowy konsument K-READ/K-TOOLTIP: `tooltip_child_read_scope.inc`; osobny numeryczny intent sprzed transportu. Exact Icon/ImageSprite19F obserwuje zastosowany pointer90 potwierdzony pełną Ghidrą, instrukcjami i receiverem runtime54; bez getterów, payloadu zasobu lub dopuszczenia innych rendererów. Odbiorcy natural PRE/POST/hidden/current. Techniczne12174 PASS; stan instalacji i odsłuch w STATUS.

- [2A20: dokładny model i wspólna właściwość](tooltipy-escape-zasady-20261020.md#celowana-statyka-i-przygotowany-odczyt-po-sesji53): TPdxRef<CReligion>/tag3 przez pełny ID/typed slot DB, bez resolvera/fallbacku; aliasy3310/3A2F exact UberWidget przez zastosowany CString368 i tożsamość kontrolera. Ghidra pełnych przepływów i instrukcje; root/inner i oba układy referencji sprawdzone w fixtures. Nie dopuszcza innych modeli/klas ani akcji. K-TOOLTIP/K-MODEL/K-READ, PRE/POST/hidden/current i final2 bez zmian. Instalacja i niepotwierdzony jeszcze odsłuch w STATUS.

- [AD9C/ED18: zakresy odczytu i Escape Zasad](tooltipy-escape-zasady-20261020.md): jeden proof ARM/SYNC/READ/final, nowe pary bez drugiego Show, MGR admission300ms bez replay. Sesja52: Grafika czytana, Escape Zasad dotarł do Mode/block1, Zestawy Pick/occluded. ED18 zawiera pasywny wariant wspólnego TitleDesc i MODEL_ROUTE22. Sesja53 zachowała dokładny descriptor/getter Religii86/tag3, a kategoria Dyplomacji doszła do odmowy właściwości3A2F korzenia. Pełne body nadal nieodebrane. Ghidra getteru/deskryptora/rejestracji TitleDesc i pełne instrukcje; odbiorca klawiatury Zestawów nadal niepotwierdzony. Popup mapy z klauzuli22 to publiczny CountryMapTooltip_political, bez nowego dopuszczenia powierzchni. Raporty, hashe i pozostałe luki u właściciela; instalacja/NVDA w STATUS.
- [Wspólne klasy, gotowość POST i kandydat7883](tooltipy-wspolne-klasy-20261020.md): exact CPdxGuiContainer/apply312F780 z Ghidry/instrukcji, bez wyjątków dla kraju lub religii; audit78 klas/67 rodzin metod, bez automatycznego dopuszczenia. Gotowość pary i typed błąd sprawdzane przed pełnym snapshotem;100 nowych niegotowych POST nie wykonuje dodatkowego sourceproof/snapshotu. Model20 i receiver Icon/19F21 dostarczają wąskie dane bez treści i bez zmiany odmowy. Core Werror/11523 PASS, niezainstalowana; runtime/NVDA niepotwierdzone.
- [Diagnostyka szczegółowa E18C](diagnostyka-szczegolowa-tooltipow-lobby-20261020.md): ślad żądanie/faza/miejsce/zakres, osobne przyczyny wewnętrzne i final2, liczony rzeczywisty start proofu, semantyka i czasy faz; v2 z kontrolą kompletności. Zamiar Zasad/Zestawów przed requestem, metadane istniejącego NativePick i popupa mapy. Core Werror i11351 PASS; bez zmiany dopuszczenia akcji. Runtime w STATUS.
- [Artefakt17D9](tooltipy-read-cost-17D9-20261020-artefakt.md): nowszy od C473, Core Werror i10595 PASS, zakres kosztu bez zmian; dodatkowa bounded telemetria właściciela popupów po odmowie RulesClose/Mode. Wynik diagnostyki nie zmienia aktywacji. MRI20 potwierdził rzeczywisty stos wejścia i ujemny stan właściciela popupów, lecz nie odbiorcę Escape; [szczegóły](zestawy-admission-20261020.md). Instalacja i runtime w STATUS.

- [Koszt odczytu i powroty, 20 października](tooltipy-koszt-i-powroty-20261020.md): MAP `read_once_boundary` obejmuje PRE, POST, cały snapshot, ukrytą treść oraz runtime z przodkami. Jeden pełny proof na zakres, final2 przed publikacją, bez cache przez operację gry lub klatkę. Timer bez postępu nie wymusza pełnego źródła/snapshotu. Jednorazowa synchronizacja rozpoznaje PRE, POST lub obie listy. Osobny log kosztu ma dokładny serial; niższy koszt nie jest dowodem odczytu NVDA. C473: Core Werror i 10 553 PASS; brak runtime nowego kodu, instalacja pozostaje 94AD. Powroty nadal wymagają dalszej pracy.

- [Odtworzenie obserwatora i proweniencja76DA,20 października](stabilizacja-lobby-tooltipy-20261020.md): świeży ROOT6C7C wykazał PRE append136. Jednorazowy strict sync własnego wpisu zachowuje resident Remove/drain/Add ledger, nową epokę i dwie nowe pary; ARM wraca do WAIT bez ponownego bind/Show lub odnowienia czasu. Inne ListChanged odmawiają. Profile mają issued serial/valid, brak danych podczas drain oznacza niedostępne zera. TT_UNSTABLE nie zamyka rodzica. Frame/provider/transport/controller/actual-Core fixtures i reader schema w artefakcie; próba76DA nadal odmawia stabilności lub przekracza czas, bieżący stan w [STATUS](../STATUS.md).
- [Wąski scope i diagnostyka synchronizacji AFAF](stabilizacja-lobby-tooltipy-20261020.md#trafiony-element-mrw-i-kandydat-afaf): po odmowie ROOT76DA i kosztownym READ_TIME dwa niezmienione ready/sourceproof w `tnp_normal_current` korzystają z istniejącego pure runner/memo/final2, wyłącznie do powrotu tej funkcji. Bez scope przez call/YIELD/klatkę; NULL zachowuje dotychczasowy odczyt. Sześć liczb sync rozróżnia kwalifikację/seam/ARM/drugą odmowę, niezależnie od pierwotnego witness; snapshot terminalny/exactserial, bez nowych RPM. [Artefakt AFAF](../build/reports/lobby-stabilization-artifact-AFAF11BECC06-20261020.md): Core Werror/3594 PASS/audit PASS, niezainstalowany. Przyspieszenie i body nie są jeszcze potwierdzone w runtime. Pełny podział czasów walidacji/oczekiwania/cleanup pozostaje luką.
- [Progress i późny wynik 94AD](stabilizacja-lobby-tooltipy-20261020.md#kolejność-gałęzi-mrw-i-kandydat-94ad): TryShared udostępnia tylko własną fazę transportu tego samego żądania. Po utracie biletu końcowy profil i terminalny provider są zapisywane raz przed zwolnieniem, bez obecnego stosu/źródła, mowy lub ponowienia. Escape/invalidate bez wyniku publikacji mają ui_result_valid=0. Current78 i retired40 mają oddzielne ścisłe schematy; profile/provider/progress nie zastępują swoich flag ważności. [Artefakt](../build/reports/lobby-stabilization-artifact-94AD2D442E31-20261020.md): Core Werror, 2769 PASS, niezainstalowany; brak runtime/NVDA. Krótki retired nie publikuje expression ani pełnego podziału oczekiwania i sprzątania.

- [ROOT z rozpoznanego kontenera](tooltipy-zrodla-kontenery-20261019.md): VT6315CE8/656D6E8 dopuszczone tylko dla ROOT, z zachowanym exact VT w binding/current. Typed dziecko, body i captured visibility pozostają TEXT-only. Pełna tożsamość modelu i źródła należy do adaptera; brak UIAction nie zastępuje tego dowodu. DLL6C7C/Core Werror/silnik578 PASS; body/runtime i NVDA nadal niepotwierdzone. Instalacja w STATUS.
- [Scope-local wynik MapSource18 października](tooltipy-dziecko-wynik-w-zakresie-20261018.md): [memo](../native/tooltip_map_source_memo.inc) w exact owner/token/TLS epoch zachowuje pierwszy pełny double sourceproof i końcowe final2; każdy hit żywe guardy/exact owned view/source/label, poison bezfallback. Key oczekiwanego source to rzeczywisty adapterorigin/pins, enriched body/ancestor proofy nie są współdzielone. Nowy zerowy memo per boundary, heapcopy i SEHcleanup; brak cache przez nativecall. Pinned41 timeout ujawnił11boundary/1.739s jako lowerbound podczasbusy, bez terminalnych provider/profile claims. AE34/CoreWerror/1997 PASS, aktualna instalacja/próba w STATUS. Zmiany wariantów Zasad naE136 potwierdzone przez użytkownika.

- [Dziecko timeout w BIND i pure boundary08F8](tooltipy-dziecko-timeout-bind-20261018.md): optional TteOps.read_boundary, opt-in MAP/TLS owner-token i final2, jawne MapSource *_at_scope; legacy NULL nadal odmawia arbitralnemu outer. Native calls poza scope, żywy transport guard po finalizacji, pierwotny TTL bez zmian. Osobne numeric pomiary boundary/factory. ECFF: rodzic i Escape potwierdzone przez użytkownika; dziecko timeout przed REGISTER/Show.08F8 gotowa, jeszcze bez próby NVDA; instalacja w STATUS.

Wspólne zależności i zakres potwierdzenia: [K-TOOLTIP](kontrakty-wspolne.md#k-tooltip).
Starsze alternatywy/etapy poniżej są datowanymi kontraktami; nie oznaczają
włączenia wszystkich tras w aktualnej DLL. Instalację i próbę określa STATUS.

- [Rodzic podczas CHILD18 października](tooltipy-kontrola-rodzica-podczas-dziecka-20261018.md): immutable request/header i tt_transport_request_owned pod lockiem rozdzielają własność producenta od source proof. Wyłącznie worker MAP/CHILD może dostać BUSY; dokładny token i natychmiastowe window/focus/pause/generation wymagane. HWND zawsze pełny proof, po DONE/callback0 pełny source także na workerze. Timeout nie odnawia zegarów, Escape neutralny przy BUSY. Runtime D0C4: rodzic/CHILD, potem background close; odczytowo tylko własny append292→293,205hidden, compat/rds1. Core Werror/transport558/navigation1002 PASS; przygotowany710, instalacja i NVDA w STATUS. Naturalne głębsze warstwy niepotwierdzone.

- [Odmówiony własny tooltip i busy reguł](tooltipy-tekst-elementu-i-zasady-busy-20261014.md): Ghidra Base30DF7A0/dispatch3134A90 oraz derived builders. handled0 + pusty wynik pomija callback Extra; `tte_root_event_kind` rozpoznaje ABSENT przy zachowanych guards, odblokowując istniejący widok odnośników TEXTu. Runtime28752: źródło z1 linkiem, stage41/source_failure0; root_absent32/engine501 PASS. `mgr_view_busy` TLS dla context168/update8 i granicy klatki: FALSE nie uprawnia do odczytu/akcji, ale nie niszczy listy; view217/controller543/actor88 PASS. Nowsze warianty BUSY są w [Zasadach](#zasady-gry) i [K-BUSY](kontrakty-wspolne.md#k-busy). Instalacja/NVDA w STATUS.

- [Przodkowie i oczekujący odczyt,15 października](tooltipy-przodkowie-i-odczyt-zasad-20261015.md): zewnętrzna ścieżka ttn_anchor/tnf_capture/tnr_path_current ma osobny limit512; prywatne poddrzewo nadal256. Dokładny reciprocal member, pełne header/property/idle/canvas/cache/source pozostają wymagane. Runtime32092/F9F9: source_failure0, WAIT_INITIAL_HIDDEN, layer293/cap316, own tree205 ukrytych, nowa kotwica przechodzi bez nativecall. Core Werror/engine519/frame91/controller804/nav816 PASS; dziecko/NVDA w STATUS.

- [Własny prefab dziecka,14 października](tooltipy-dziecko-wlasna-warstwa-20261014.md): [tooltip_map_layer.inc](../native/tooltip_map_layer.inc) i ttm_source_snapshot. Fresh MapDocument dopuszcza wyłącznie dopisanie prywatnych typed cache widgets na końcu layer, bez zmiany modelu/modalności/path/root lub zwykłych siblings; stare kopie nie są modyfikowane. Scope sprawdza wszystkie zależności dwukrotnie przed użyciem. Ghidra1F4AAA0/instrukcje i RPM11988: własny prefab292→293, Extra identyczne, wcześniejsza odmowa stage131/quarantine. Nowy proof runtime read-only PASS, map_layer72/engine501/navigation816 PASS. Odsłuch potwierdził tylko root tekst/link, dziecko nadal wymaga próby; instalacja w STATUS.

- [Koszt źródła lobby,14 października](../build/reports/tooltip-map-source-contract-20261014.md): ttm_source_snapshot korzysta z per-thread scope czystego RPM; zachowuje wszystkie dotychczasowe guards i dwa finalne świeże odczyty każdego zakresu, także nieczytelne↔czytelne. Limit8192/512KiB, __finally/zero/free, brak scope przez nativecall/ramkę. Reprezentatywny runtime:406→16ms,588252→4515 RPM; nie jest dokładnym fokusem użytkownika. Core Werror/scope366/navigation816 PASS. Log tooltip-preparation obejmuje odmowy przed aktorem, same liczby. Instalacja/NVDA w STATUS.
- [Wątek GUI wyboru państwa](../build/reports/tooltip_engine_lobby-thread-contract-20261009.md): osobny graf lobby phase1, app4B8=4, primary HWND/TLS GUI; Ghidra tasków EC2720/EC2750→DC9980→313AB50 oraz polityka primary z instrukcji. Pomiar13084 potwierdza dwa zgodne snapshoty tożsamości; nie zastępuje dowodu widoczności lub ramki. Tlto obsługuje aktora i reader panelu, origin_kind przypięty po tnp_begin; FrontEnd bez rozszerzenia. Core Werror/lobby_thread_owner100/navigation816 PASS; instalacja i odbiór w STATUS.
- [Źródło tooltipa przypisań](../build/reports/tooltip-input-source-contract-20261009.md): osobna ST_INPUT_SLOT, dwa production row samples i zachowany normalized stamp, selected model/surface, wrapper1532/exact1493 oraz source1494. Bez getterów/remap/capture/profilu. Core Werror/settings_source645 PASS; pomiar obu slotów13084 capture/current1 i puste źródła. Instalacja/próba NVDA w STATUS.
- [Cała operacja panelu na HWND](../build/reports/tooltip-hwnd-ui-contract-20261009.md): wspólny proof/use w jednym callbacku, resident UI do drain, Speech PIN, odroczone child/return, bez późniejszego worker receipt. Core Werror/hwnd_ui410/controller391/navigation795 PASS; bieżąca instalacja i runtime w STATUS.
- [Read-only savedframe proof na HWND](../build/reports/tooltip-hwnd-read-contract-20261008.md): osobny mailbox/EVENT, actual Tto, reader[1], receipt frame/ctx/age i pin storage do callback0. Bez native replay, pierwotny publicationTTL, wspólny limit pojedynczego klawisza500ms. Stan build/runtime w STATUS.
- [Walidacja panelu CURRENT/BUSY/CHANGED](../build/reports/tooltip-ui-validation-state-contract-20261008.md): trwająca klatka zachowuje stos i pending ticket, bez odczytu starej treści lub ponawiania akcji. Commit dopiero po świeżym proof; terminalna odmowa dziecka zachowuje rodzica. Stan kompilacji/instalacji i runtime w STATUS.
- [Naturalny adapter FrontEnd — Core3F32](../build/reports/tooltip-natural-runtime-contract-20261008.md): canonical prepare/bind/Show, rzeczywista klatka, Hide/canvas drain, niezależna kopia do dwóch list. ROOT i DerivedEU5 zagnieżdżenia, bez direct3141ED0 i ręcznej geometrii. Core Werror/engine494/nav710 PASS; runtime/NVDA w STATUS.
- [Reader](../build/reports/tooltip-natural-read-contract-20261008.md), [provider](../build/reports/tooltip-natural-provider-contract-20261008.md), [nested prepare](../build/reports/tooltip-natural-nested-contract-20261008.md): saved public frontier, TEXT3C8, dwie listy i osobne readery; bind/Show/Hide raz, maintenance pre przed ARM, cleanup2000/Q i pełny parser compound. Provider70/natural_frame82 PASS. Nieznane/prywatne modele i wiele sekcji odmawiają.
- [Witness i gotowość mapy19 października](tooltipy-witness-i-gotowosc-mapy-20261019.md): start43/7D02 osiągnął Show, odmowa w WAIT_WITNESS; frame_reason4 pochodzi z cleanup i nie dowodzi pierwotnej przyczyny. Przygotowana9550 zatrzaskuje fatalny wynik/etap przed abort oraz numeryczny epizod Map surface, bez zmiany guardów/TTL/wejścia/RPM. Zera oznaczają brak wykonania/latch, nie sukces. Ograniczenia i sprawdzenia w raporcie, instalacja w STATUS.
- [Dokładniejsza odmowa listy witness](tooltipy-lista-witness-diagnostyka-20261019.md): V45 potwierdza LIST_CHANGED przed ready, ale jeszcze bez konkretnej klauzuli. Consumer-only kind/reason/mask zachowuje pierwszą odmowę przez cleanup; ten sam porządek i liczba odczytów, guardy i waitability. Nowy bounded Capstone potwierdza wcześniejszą Ghidrę: reset cursor/end na normalnym powrocie walkera. Wynik buildu i instalacja w STATUS; diagnostyka nie jest naprawą dziecka.
- [Własność wątku FrontEnd](../build/reports/tooltip_engine_frontend-thread-contract-20261008.md): Ghidra/pełne instrukcje/task policy, stack HWND oraz datowany RPM zgodnego EXE; primary TLS, właściwy application/idler/presentation/context. Thread-owner72 PASS. Nie rozszerzać na loading/game idler; callback frame_owned dopuszcza ctx168ON, natywne operacje wymagają idle.

- [Geometria i bieżąca odmowa](../build/reports/tooltip_engine_geometry-contract-20261008.md): Ghidra settera8/5 i ścisły wyjątek ukrytego Box (356 PASS) nie obejmują całego tooltipu. [Diagnostyka pierwszej bramki](../build/reports/tooltip_engine_root-reasons-contract-20261008.md) zachowuje warunki i odczyty, rozdziela modele350–367 i storage/hidden380/381; Core Werror/silnik381 PASS, instalacja i próba w STATUS. [Native Show/full update/Hide](../build/reports/tooltip_engine_native-open-contract-20261008.md) jest niewłączoną alternatywą; [pełny scratch](../build/reports/tooltip_engine_fullscratch-contract-20261008.md) nie zamyka wątku/canvas/fault cleanup.

- [Panel i wspólny silnik, 8 października](tooltipy-panel-i-silnik-20261008.md): tooltip_document.c/controller.inc, dwie listy, stos16 warstw, asynchroniczne tickets, osobne pozycje i powrót. [Klawisze](uzgodnienia-obslugi.md#tooltipy--uzgodniony-panel-i-zagnieżdżenia): Lewy Alt+T jeśli wolne, Tab/Shift+Tab, Góra/Dół/Home/End, Enter dziecko/powtórzenie, Escape jedna warstwa. Stan instalacji i próby w STATUS.
- tooltip_key_policy.h/input.inc/key_bindings.inc: własność fizycznego T, bez AltGr/NVDA/systemu. Świeże podwójne próbki358 akcji/463 slotów oraz GUI dały FREE w PID52592; nie jest to trwała zgoda. [Kontrakt](../build/reports/tooltip-alt-t-contract-20261008.md). Nie zmienia przypisań/capture; SI_INPUT_ACTIONS_ENABLED=0.
- tooltip_engine.inc: [Ghidra/instrukcje/ABI](../build/reports/tooltip_engine_contract-20261008.md), własne właściwości30DF7A0/STooltipData48h; pochodny CTooltipManager62F0648 obok bazowego642D7C0. [Wspólny child builder C35DC0](../build/reports/tooltip_engine_game-child-contract-20261008.md): prywatny view/cache, pełny parser C36320 i własny ExtraTooltipInfo z nativefactory C348E0. Manager1F4BB10 może Show, dlatego nie jest wywoływany. DATA/UIAction/tag3/wiele sekcji odmawiają całego dokumentu; literalne TooltipText wymaga readback. Stan próby runtime podaje STATUS.
- [Brak wspólnego modelu roota](../build/reports/tooltip-root-missing-model-20261008.md): dwa snapshoty PID15228 potwierdzają unresolved ExtraTooltipInfo i zależny direct306VOID; nie dowodzą utraty źródła. Ghidra31365E0/C34760/C348E0 potwierdza ogólny CandidateAdded dla custom prefaba. Binding3141900→3141670 emituje event4 także bez PROPERTY381; wymagany osobny preflight przed fabryką. Constructor3140E80 ustawia supply101=1, więc nie jest to dowód reentrancy; nie usuwać bramki TEXT101 bez kontraktu captured layout callbacka. Implementacja i sprawdzenia poniżej; bez nowego odbioru runtime.
- [Własny root model](../build/reports/tooltip_engine_root-model-contract-20261008.md): osobny ROOT mode z oryginalnym definition cache,256 resident ownerów/seriali bez przenoszenia borrowed record do innego prefaba, typed cache nadal8, readback ExtraTooltipInfo/ContextMenu i sourceAny bez fallbacku. Core Werror/engine301 PASS, zainstalowany82C8; stan próby w STATUS. Event4 guard i świeżość także przed child bindami.
- [Captured visibility TEXT](../build/reports/tooltip_engine_captured-visibility-contract-20261008.md): rozpoznany request791520→84DC10→351D310/351CB50→3113BE0 zachowuje pointer własnego TEXT, następnie728FB0 aktualizuje requested visibility. Typ self jest odczytywany z requestu, nie stałym38. Wymagane borrowed self i pełny F8/parent resolve final0, empty chains, leaf, hidden root18/ancestors8 i brak indeksu canvasu.3102E50/31B3440 potwierdzone Ghidrą/instrukcjami. Własne381 na enabled capturedTEXT odmawia przed dispatch; VOID/guard oraz VT260/278 sprawdzane świeżo. Stamp obejmuje callback/request i DocCurrent także bez306; native_ready/hidden ponawiane po preflight przed dispatch/flush. Silnik301 PASS, odbiór runtime/NVDA w STATUS. Bez dowolnych AST/getterów i raw101/flag writes.
- [Filtr event4 prefaba](../build/reports/tooltip_engine_root-event4-contract-20261008.md): exact VT6563ED0/fn328D870, CPdxGuiSizePercentEventFilterHelper; Ghidra/instrukcje328D870:57 potwierdzają event4 no-op bez odczytu owner18/20. Wyjątek tylko widget138 i geometryFALSE; helper nie jest Widget. Kontener3286BF0 nadal wymaga własności; pomiar47220 potwierdza bezpośredniego potomka. Core82C8 odmawia stage280 przedfactory. Delta filtra Core3C1A: Werror/silnik313 PASS. [Bieżący STATUS](../STATUS.md) podaje instalację i odebraną odmowę stage280/275; pełna geometria8/5 jest w analizie, bez nowej naprawy lub potwierdzonego panelu.
- [Wspólne odświeżenie czterech list](../build/reports/tooltip_engine_refresh-contract-20261008.md):31409E0 dla supply0/18/30/48, rozpoznany flush i processing100 z matched heap cleanup.3141440 obsługiwał tylko pustą listę48 w pomiarze191 węzłów. Runtime text8F/visible306 różnią się od tokenów90/307. Callback entry+1C8 rozdziela widget, teksturę i modyfikator; końcowy requestedHidden potomka jest częścią dowodu. Każdy exactTEXT wymaga zgodnego rendererD0/backref i znanych listenerów/filtrów; supply101/cursor/nieznane trasy odmawiają. Progress wymagający zmiany layoutu odmawia na stage213. Szczegółowe bramki TEXT270–275. CoreD532 zainstalowany, test silnika194 PASS; odbiór runtime/NVDA w STATUS, bez domniemania zgodności wszystkich tooltipów.
- tooltip_transport.inc: [resident aktor HWND](../build/reports/tooltip-transport-contract-20261008.md), input/queue500ms, rozpoczęty odczyt2000ms/max2500ms od klawisza, bez odnowienia. Serial, cancel/SEH i własność do zakończenia callbacka; TT_TIMEOUT osobno od zmiany źródła. [Diagnoza FAEB i profil QPC](../build/reports/tooltip-timeout-diagnosis-20261008.md). Settings source_current używa świeżych bounded ranges wybranego źródła; pełny proof przed/po native cleanup. Wynik po timeout nie jest publikowany.
- tooltip_access.inc/map_source.inc: rzeczywiste źródła Ustawień/menu/lobby, własne frozen proof, prywatna mowa i brak przecieku Enter/Escape do źródłowego ekranu. Własne drzewo kraju bez widgetu/headeru nie jest sztucznym COUNTRY,id. Zwykły actualTEXT bez własnego popupa może dostarczyć widok swoich rzeczywistych odnośników. Potwierdzony brak, nieobsługiwany format i utrata źródła to odrębne wyniki.
- [Getter Ustawień i sonda, 7 października](tooltipy-ustawienia-getter-20261007.md): Ghidra oraz instrukcje39FC30→2B174C0→1F61110→6CAB60 wskazują GUI entry1532+20; descriptor75C4928 CUTF8String, nie actualSetting+20. Read-only PID52592 potwierdził stabilny odczyt BOOL/INT/FLOAT/ENUM przed i po pełnej walidacji opcji: [metadane](../build/reports/settings-tooltip-source-52592-20261008.txt). To historyczny pomiar samego body; nie obejmuje nagłówka zastosowania i warunkowych powodów blokady z GUI ani odbioru panelu NVDA.
- [Punkt startowy tooltipów](tooltipy-punkt-startowy-20261007.md) jest historyczny. Bieżący panel, instalacja i wynik próby w raporcie z8 października oraz najwyższym STATUS; bez kampanii i celowania myszą.
- settings_tooltip.inc rozpoznaje pojedynczy tooltip własnej strony (stos1C0/stride20/count1CC, źródło TEXT/entry1532). Wyjątek nawigacji i natywne usunięcie3136970 nie są czytnikiem ani metodą otwierania. Ghidra31365E0/3136970, runtime/inverse PID50060; zakres NVDA w STATUS.
- Parser map_country_public_text.inc usuwa rozpoznane wrappery/odczytuje publiczne nazwy; nie pobiera body podpowiedzi. Liczniki Podsumowania, relacje Dyplomacji i ROWLIST ostrzeżenia zestawu nie mają jeszcze pełnych wyjaśnień tooltipowych.
- Potrzebny osobny kontrakt źródło–model–formatter/otwarcie–wynik–powrót, ABI/wątek i świeża walidacja. Nie rozszerzać wyjątku Ustawień na nieznane popupy, nie używać3136AD0 według dawnej błędnej nazwy i nie dereferencjonować usuniętego tooltipa.

## Ustawienia modów — CMM, analiza skryptowa

- [Źródła i ograniczenia](ustawienia-modow-cmm-20261007.md): zainstalowane FU1.8.2/CMF2.4.1, 7 października2026; nie jest to kontrakt żywych adresów ani wynik Ghidry/NVDA.
- `cmm_open_menu` (autor: domyślne M), menu pauzy `CMM_PAUSE_MENU_BUTTON` oraz pasek akcji `cmf_core_mod_menu_button`. Pełna sekwencja rejestracji/wyboru/Toggle, nie samo ustawienie flagi.
- `cmm_window`: open AND ready; close czyści open/search, open-gate czyści ready. CMMHomeCountry/`cmm_home_tag` może używać kraju przechowywania CMF przy braku kraju gracza: przewidziany odczyt w lobby, runtime niepotwierdzony.
- Dynamika mod/tab/group/setting pochodzi z list flag CMMHomeScope. `Scope.GetFlagName` wiąże wiersz z metadanymi/cache; nie rozpoznawać tylko po podpisie.
- CMMCanEditSetting/cache wymaga właściwego kraju, stanu/uprawnień/hosta. FU: 10 globalnych ustawień, 2 zakładki, 3 grupy. Checkbox/lista/suwak wykonują scripted GUI z konkretnym scope i callbacki; inny model niż natywne Ustawienia EU5. Apply/reset może zmieniać świat kampanii.
- Użytkownik ograniczył etap do analizy; własne wejście/odczyt/aktor niewdrożone. Następny pomiar w lobby bez Graj po przygotowaniu wskazanego przez niego mechanizmu. Nie zmieniono DLL/konfiguracji, nie uruchomiono gry lub skryptów.

## Instalacja, narzędzia i niewdrożone kierunki

- [Warsztat profili GUI](podpisy-przyciskow-wdrozenie-20261024.md) i [procedura](metoda-kontraktow.md#od-deklaracji-gui-do-kontraktu-dll): jawna instalacja, próbka, profil menu/Twórców i raport; wspólne rozwinięcie deklaracji oraz kontrola pochodzenia i luk. Raport rozdziela widget, poddrzewo, tekst, stan i akcję. Dopasowanie kosztowe pozostaje offline, a wyrażenia modelu nierozstrzygnięte. Datowane narzędzia niżej zachowano jako dowody; DLL nie wymaga parsera GUI/Pythona. Stan wspólnego punktu wejścia i jego sprawdzeń określa raport właścicielski.

- [CK3, rozwinięcie czterech przycisków menu](proba-ck3-menu-offline-20261024.md#druga-próba-rozwinięcie-deklaracji): rzeczywisty przejrzany podzbiór guimap ceb082e/MIT, using/block/override,8 plików/18 zależności;8/8 węzłów z dziećmi zgodnych z archiwum. Fixtures ujawniły akceptację EOF w bloku; wrapper odmawia niekompletnych klamer. Drogę settera i lokalizację uzupełniają późniejsze raporty w sekcji publicznego tekstu; nazwa fabryki pozostaje niepełna. Narzędzie offline, bez importów referencyjnych/gry/DLL; bez nowego kontraktu runtime.

- [CK3, pierwsza próba offline menu](proba-ck3-menu-offline-20261024.md): archiwum2315/FIFO, cztery dolne przyciski4/4 podpisów i3/3 nazwanych; syntetyczny brak/powtórzenie po4 optymalne warianty. Własny parser obrysów i wyrównanie bez importów CK3; bez pełnego using/block i bez nowego kontraktu runtime. Zalecana adaptacja z jawną niejednoznacznością; następnie rozwinięcie dzieci tych samych4 przycisków.

- [CK3 Access, przegląd24 października](ocena-ck3-access-20261024.md): HEADceb082e/23 października,153 commity od lokalnej3c8e605,34 pliki i aktualnaMIT; bez uruchamiania/importu, testów lub przejęcia kodu. Parser GUI/strukturalne pairing/derive i raport luk to użyteczne wzorce narzędzi; nie nowe dopuszczenie K-GUI/K-MODEL/K-ACTION. Czytnik live istnieje, Enter aktywacji nadal planem, explain bierze statyczną pełną lokalizację. Trasa root tooltipu nie rozwiązuje zagnieżdżeń/synchronizacji EU5. Zalecany ewentualny zakres: odczytowe porównanie jednego znanego publicznego okna z istniejącą próbką, po osobnym zleceniu.

- [Update-InProcessCore.ps1](../Update-InProcessCore.ps1): zamknięta EU5, zgodny EXE, manifest czterech własnych plików, kopia/rollback; opcjonalny ProxyPath. [Install-InProcess.ps1](../Install-InProcess.ps1): Active/Passive/Remove. Nie uruchamiać ich tylko dla sprawdzenia dokumentacji.
- [build/inprocess-install.json](../build/inprocess-install.json) jest ostatnim manifestem, nie świeżym odczytem instalacji. Każdy przyszły start wymaga nowej zgody terminalowej, bez trwałej reguły prefiksowej; wykorzystane launchery są jednorazowe.
- [Sonda aktywacji](../native/menu_activation_probe.c), [live diagnostic](../native/inprocess_live_diagnostic.c) i map probes odczytują; nie są kanałem aktywowania callbacków przez terminal.
- [Pomiar zasobów](pomiar-zasobow-mapy-20261004.md): CPU/GPU/RAM/dysk, fokus i ograniczenia próby 50%. Nie wynika z niego koszt aktywnej nawigacji lub automatyczna zgoda na zmianę konfiguracji.
- [PL/EN](zaleznosc-od-jezyka-20261005.md): zbadany, niewdrożony kierunek pełnej wielojęzyczności.
- [Kanał MCP, 28 października](mcp-diagnostyka-542f-20261028.md): lokalny serwer STDIO został przygotowany i zarejestrowany. [IPC](../native/diagnostic_bridge_transport.inc), [autoryzacja](../native/diagnostic_bridge_authorization.inc) i [broker workera](../native/diagnostic_bridge_worker.inc) mają osobny identyfikator sesji/żądania, publiczne metadane i ACK obu części Twórców. Pierwsi odbiorcy: menu ID8/otwarcie oraz Twórcy ID16/Wstecz. Brak ogólnego dostępu do pamięci, wejścia lub callbacków. Stan testów, instalacji i pomiaru runtime wyłącznie w raporcie właścicielskim/STATUS; historyczna [propozycja](sterowanie-diagnostyczne-przez-asystenta-20261005.md) nie jest opisem bieżącego wdrożenia.
- Nie przywracać OCR/news/remapu, nie zakładać dostępu do tooltipów, kampanii lub pełnych ukrytych nazw. Przy nowym kontrakcie dopisz źródło i zakres dowodu, zamiast przepisywać całą historię.


# Mapa wspólnych kontraktów EU5 Access

Przegląd istniejącego kodu, indeksu API i wskazanych raportów:
18 października 2026. Bez nowego pomiaru gry, dekompilacji lub testów.
To mapa zależności i granic użycia, nie nowe uniwersalne API.
Procedurę uzupełniania opisuje [metoda kontraktów](metoda-kontraktow.md).

RVA i układy obiektów pozostają przypięte do EXE wskazanego w
[indeksie API](api-index.md). Datowane raporty są źródłami kontraktów;
[STATUS](../STATUS.md) określa ostatnią instalację i zakres prób użytkownika.
Określenia „gotowe” i „zainstalowane” ze starych raportów nie są świeżym
sprawdzeniem procesu. Kontrakt ma oddzielne dowody statyczne, fixtures,
runtime i NVDA; żadna zbiorcza etykieta PASS ich nie zastępuje.

## Zależności i odbiorcy

Każdy wiersz opisuje wymagania semantyczne. „Wymaga” nie oznacza bezpośredniego
include ani wykonywania wszystkich kontroli przy każdym odczycie bajtu.
K-EXE obowiązuje odczyty i wywołania zależne od układu gry; własne algorytmy
na fixtures nie potrzebują uruchomionego EXE. Warianty mogą wymagać dodatkowych
warunków z pełnego raportu. Przed zmianą sprawdź odbiorców również w kodzie.

| Kontrakt | Wymaga | Znani odbiorcy / zakres wpływu |
| --- | --- | --- |
| [K-EXE](#k-exe) — wersja i sesja | Zgodny plik oraz świeża tożsamość procesu dla runtime | Wszystkie wiązania gry; instalacja i sondy. |
| [K-GUI](#k-gui) — korzenie i powierzchnia | K-EXE | Czytniki okien, bindery i aktywacje; źródła tooltipów. |
| [K-MODEL](#k-model) — model i członkostwo | K-EXE; K-GUI przy wiązaniu z ekranem | Kraje, kategorie, ustawienia, Mody/DLC i Zasady. |
| [K-TEXT](#k-text) — ciąg i publiczny tekst | K-EXE/K-MODEL przy pobieraniu; K-GUI dla tekstu ekranu | Podpisy menu i Wstecz Twórców, publiczne nagłówki, zakładki i treść paneli oraz widoków zastępujących menu w 5D52, dokumenty, zakładki kraju, tooltipy i opisy Zasad. |
| [K-INPUT](#k-input) — własność klawisza i pozycja | K-GUI oraz bieżący kontroler/fokus/pauza | Wszystkie tryby nawigacji, formularze i panel tooltipów. |
| [K-HWND](#k-hwnd) — wątek, transport i własność | K-EXE, K-GUI, K-INPUT; właściwy kontekst konkretnej operacji | Aktory, natywne formatowanie nazw, odczyt/publikacja tooltipu. |
| [K-ACTION](#k-action) — operacja i ACK | K-GUI, K-MODEL, K-INPUT, K-HWND | Otwarcie/powrót, wybór, przełączniki, zapis i Zastosuj. |
| [K-LOCALE](#k-locale) — aktywna lokalizacja | K-EXE, właściwe źródło/model; K-HWND przy formatterze | Nazwy drzewa i kategorii, cache i odbiorcy ich stempli. |
| [K-READ](#k-read) — zakres zależności czystego odczytu | K-EXE; pełne warunki opakowanego czytnika | Źródło tooltipów lobby, zakładki, liczniki i Zasady. |
| [K-BUSY](#k-busy) — stan przejściowy i termin | K-GUI, K-INPUT oraz proof specyficzny dla operacji | Zasady, panel tooltipów; osobno oczekiwanie Zastosuj. |
| [K-TOOLTIP](#k-tooltip) — źródło, dokument i powrót | K-GUI, K-MODEL, K-TEXT, K-INPUT, K-HWND, K-BUSY; K-READ w adapterze lobby | Alt+T i rzeczywiste odnośniki treści; wariant FrontEnd/lobby. |
| [K-SPEECH](#k-speech) — publikacja i prywatność | Ważny wynik źródłowy i bieżący guard; K-HWND w trasie panelu tooltipów | Mowa publiczna/prywatna, edytory i diagnostyka. |

## K-EXE

**Wersja pliku i tożsamość sesji.** Hash EXE wiąże statyczny kontrakt z
obrazem gry; adres obiektu wymaga bieżącej sesji i walidacji. Manifest
własnych plików opisuje instalację, nie aktualny stan GUI.

- Kod: [rdzeń](../native/eu5access_inprocess.c), [aktualizator](../Update-InProcessCore.ps1).
- Źródło: [warunki indeksu API](api-index.md), [reguły instalacji](../AGENTS.md).
- Granica: znaleziony nowy adres nie dowodzi zgodności układu/ABI. Przed
  wymianą DLL zamknięta gra, zgodny EXE, manifest własnych plików i kopia;
  start nadal wymaga osobnej jednorazowej zgody. Ten przegląd nie mierzył instalacji.

Warsztat po patchu: [generator kandydatów RTTI](../tools/derive_eu5_gui_types.py)
→ [procedura aktualizacji](metoda-kontraktow.md#po-aktualizacji-exe)
→ osobny profil odczytu i akcji. Odbiorcy: sondy i przygotowanie kontraktów
K-GUI/K-TEXT/K-MODEL/K-HWND/K-ACTION. Wynik generatora nie zmienia bramki
produkcji. [Zakres i ograniczenia mechanizmów CK3](ck3-zgodnosc-aktualizacje-20261111.md)
mają jednego właściciela; bieżący [port DB67](zgodnosc-eu5-db67-20261111.md)
zawiera własne pomiary EU5.

[Katalog i sprawdzanie aktualizacji](katalog-i-aktualizacje-gui.md):
K-EXE i statyczny K-GUI → porównanie plików, deklaracji i zależności,
ponowne RTTI i kolejka pomiarów. Odbiorcy to warsztat portu i właściciele
kontraktów. Zmiana EXE oznacza ponowną weryfikację K-MODEL, stanu,
K-HWND i K-ACTION dla odpowiednich odbiorców także przy zgodnym GUI.

Etap DB67/Core362D: osobne profile → czytnik542F/publiczne ID1–9 → lokalny
proof animacji initial/release i preflight punktu → aktor HWND → ACK obu
powierzchni Twórców. Odbiorcy: worker fizyczny i broker MCP. Szczegóły oraz
ograniczenia pozostają w [raporcie właścicielskim](zgodnosc-eu5-db67-20261111.md#instalacja-core362d-i-pointowy-preflight).
Pure geometry callback nie działa wewnątrz aktywnego RDS; zachowane
zależności są później odczytywane ponownie. Zmiana nie dopuszcza kontrolerów
innych okien ani dalszej ścieżki materiałów Textboxów.
## K-GUI

[Odczyt frontendu 5D52](port-odczytu-5d52-20261202.md) wiąże exact K-EXE
z potwierdzonymi korzeniami K-GUI i Textbox K-TEXT. Odbiorcą jest
izolowany Core odczytowy i jego cztery klawisze nawigacji K-INPUT.
Potwierdzenia stanu i odczytu nie dopuszczają akcji K-HWND/K-ACTION.

**Korzeń, fizyczna ścieżka i powierzchnia.** Odkrycie podłączonego widgetu
nie dowodzi bieżącej widoczności lub możliwości aktywacji. Obsadzony slot,
stan przodków, warstwy, modalność i zasłonięcie mają odrębne znaczenie.

[Sonda frontendu 5D52](wspolny-frontend-5d52-20261209.md) koreluje
metadane warstw, wymiary, listę priorytetową i kandydatów na pozycje.
Jej wynik służy wyznaczeniu zakresu próby K-GUI. Publikacja tekstu
wymaga również potwierdzenia pochodzenia i bieżącego stanu.

[Kandydat 8569](wspolny-frontend-5d52-20261209.md#próbna-edycja-i-akcje-frontendu)
wiąże K-GUI z konkretnym callbackiem i odbiorcą K-MODEL. K-HWND i
natywne trafienie dopuszczają parę zdarzeń K-ACTION. Potwierdzenie
czyta zmianę widżetu i modelu, stopki lub ekskluzywnego widoku menu.
Zapis wymaga dodatkowo zmiany metadanych pliku ustawień.

[Kandydat ECD7](wspolny-frontend-5d52-20261209.md#wspólny-kolektor-i-edycja-wartości)
buduje pozycje z rodzin widżetów K-GUI i K-TEXT. Akcje K-ACTION
wiążą pozycję z modelem i wymagają osobnego potwierdzenia stanu.
Zmiana wartości używa przypiętej sygnatury klasy K-MODEL na K-HWND,
po sprawdzeniu widżetu i natywnego trafienia.

[Procedura deklaracji i próbek](metoda-kontraktow.md#od-deklaracji-gui-do-kontraktu-dll)
przygotowuje kandydatów do kontraktu. Rozwinięcie szablonu i dopasowanie
strukturalne offline nie dopuszcza bieżącego odczytu lub akcji. Profil
ogranicza publiczny zakres; runtime wymaga własnej tożsamości i stanu.

Warsztat Modów/DLC DB67,13 listopada: K-EXE → ograniczony kolektor K-GUI
→ wiązanie callback/model K-MODEL → metadane katalogów i sonda. Odbiorcy:
[kolektor](../native/db67_mods_metadata.inc), [binder](../native/db67_mods_binding.inc),
[katalog](../native/db67_mods_catalog_metadata.inc), fixtures i
[sonda](../native/db67_mods_probe.c). To moduły badawcze poza Core;
oddzielne zakresy RDS nie dowodzą jednego atomowego czytnika treści.
Nie dopuszczają K-TEXT, K-ACTION ani publikacji ukrytego panelu.
Stan otwarty/zamknięty, właścicieli list, odrzucone hipotezy i brakujące
warunki akcji utrzymuje [raport właścicielski](mody-dlc-port-db67-20261113.md).

Sesja60/542F: [CharacterTooltip po wyborze kraju](tooltipy-escape-zasady-20261020.md#sesja60--blokada-po-wyborze-kraju)
to nowy nierozpoznany wariant: Container656D6E8/nonzero origin z fizyczną
ścieżką source do ownera lobby poza Listą, bez row-cache/redirectu.
Dwie spójne próbki/final2 i publiczny zasób identyfikują okno, ale nie
uprawniają do rozszerzenia listowego READ, dismiss lub natywnej aktywacji.
Świeży log po zmianie fokusu nadal odmawia surface6/clause16. Nowy czytnik
ScrollVBox nie został w tej próbie uruchomiony. Kontrakt rodziny pozostaje luką.

- Kod: [odkrywanie korzeni](../native/gui_root_discovery.inc),
  [aktywacja menu](../native/menu_activation.inc).
- Dowody: [konteksty GUI](konteksty-gui-eu5-20260930.md),
  [stan i picker](stan-ok-i-warstwy-ghidra-20261001.md),
  [korekta slotów po Zastosuj](mody-dlc-zastosuj-20261006.md#pierwsza-próba-i-korekta-tablicy-korzeni),
  [odzyskanie grafu Ustawień](../build/reports/frontend-settings-recovery-regression-20261008.md).
- Granica: para flag menu nie jest predykatem dowolnego przycisku;
  odzyskany kontekst nie otwiera wejścia do zasłoniętego menu.
- Wariant READ lobby: [naturalny popup wiersza Listy](lista-krajow-podpowiedz-blokujaca-20261018.md),
  [proof źródła](../native/map_list_popup.inc) i [osobne surface](../native/map_activation.inc).
  Origin/cache/redirect, fizyczna ścieżka do bieżącej Listy i pełny Country ref
  dopuszczają tylko nawigację Map, MPC/MCO oraz lokalny odczyt MLS.
  Fizyczny wiersz nie dowodzi członkostwa w logicznym źródle: konsument nadal
  sprawdza własny header/member według K-MODEL. READ sam nie uprawnia do akcji
  ani nie zastępuje modalności, fokusu, capture, korzeni lub pickera.
  Globalny strict i tooltip engine pozostają odrębne; późniejsze warianty
  aktywacji są opisane poniżej. Sam wariant READ nie usuwa popupa.
  Runtime V3 w sesji5860 potwierdził dwie zgodne próbki/final2 i READ1/strict0;
  nie potwierdza odsłuchu NVDA ani natywnej aktywacji.
- Osobny [precondition MLS](sortowanie-podpowiedz-wiersza-20261018.md) dopuszcza
  ten sam rozpoznany row-popup wyłącznie do pełnej kontroli natywnego punktu
  sortowania. NativePick special0/rootexact, blocked/mode, freshness/repeat
  i event12/13 pozostają wymagane. Historyczny A42E dotyczy tylko MLS i mowy,
  bez zmiany CountrySelect albo dismiss. ACK wymaga świeżej zmiany modelu.
- Osobne [otwarcie Rules przy pustym wyborze](wybor-kraju-i-puste-zasady-20261018.md):
  zaimplementowany opening-only precondition dla CLOSED i znanego row-popupu,
  nadal pełny NativePick special0/rootexact, blocked/mode, freshness/repeat
  oraz event12/13. Read/edit/OPEN ACK/close nie dziedziczą tego wyjątku.
  Kod zbudowany w AEFF; stan instalacji i prób w STATUS. Rules activation174 oraz
  read-scope64 PASS. To nie globalna zgoda ani potwierdzenie natywnego skutku.

## K-MODEL

Diagnostyka odmowy RulesClose ma osobny wąski wariant właściciela
`CUIActionMessagePopup`: [kontrakt](potwierdzenie-anuluj-kontrakt-20261020.md),
[sampler](../native/menu_mode_popup_diagnostic.h). Używa własnego final2
po zakończeniu natywnych Mode; nie współdzieli ich zakresu i nie jest bramką
aktywacji. Odbiorcy: telemetria `menu_activation.inc` oraz actual-Core
fixture. Typ/lista właściciela nie potwierdzają top layer ani Anuluj.
MRI20 jest wcześniejszą próbą ujemną przy block0. Sesja52/AD9C po
rzeczywistej odmowie Mode potwierdziła block1 i typed model; rekord
DialogConfig wskazuje jego pole self+70. [Pochodzenie i luki](tooltipy-escape-zasady-20261020.md#rzeczywisty-mode-i-dialogconfig).
Pełna najwyższa warstwa, poprawiony sampler ścieżki i binder Anuluj nadal
nie są potwierdzone; brak uprawnienia do wywołania modelu lub zerowania blokady.

**Typ, właściciel i członkostwo w źródle.** To rodzina osobnych wiązań,
nie jeden resolver. Wymagane są pełne referencje/generacje i zgodność
modelu z konkretnym wierszem, źródłem oraz ekranem. Samo RTTI nie wystarcza.

- Reprezentatywne warianty: [wybór kraju](wybor-kraju-z-drzewa-20261004.md)
  i [model/select](../native/map_country_select.inc),
  [dwie listy modów](mody-dlc-edycja-20261006.md) i
  [binder edycji](../native/dlc_mods_edit_binding.inc),
  [supplied member reguły](zasady-gry-odczyt-i-zmiana-20261014.md) i
  [binder kontrolek](../native/map_rules_controls_binding.inc).
- Zakres: pełny country ref, ID moda i para rule/setting to różne tożsamości.
  Nie zastępuj ich numerem wiersza ani wspólnym offsetem na podstawie nazwy.
  Pomiary tych wariantów nie dowodzą zgodności pozostałych modeli.
- Pin Rules dopuszcza także dokładne provider0/fullrefFFFFFFFF/country0;
  mieszane tuple nadal odmawiają, zmiana empty↔filled unieważnia handler/ACK/close.
  [V3 EFE6](wybor-kraju-i-puste-zasady-20261018.md) potwierdził źródło1714/locale
  final2 oraz dwie spójne rundy; jedna mutacja reason6 została odrzucona.
  Trzy reprezentatywne indeksy nie dowodzą historycznego podświetlenia/requestu.
  Select w AEFF wymaga osobno unique membership popupowego Country
  w zachowanym pełnym źródle i świeżego member/ref; sam fizyczny row nie wystarcza.

## K-TEXT

**Reprezentacja ciągu, semantyka publicznego tekstu i parser.** Najpierw
ustalony ciąg/formatter, następnie rozpoznane formatowanie i kompletna treść.
Odczyt ciągu nie dowodzi jego obecności na ekranie. Prywatne edytory nie
przechodzą przez filtr publicznych opisów.

- Wspólny wariant [publicznych podpisów przycisków](podpisy-przyciskow-wdrozenie-20261024.md) w Core BE00: menu ID1–9 i Wstecz Twórców. Wymaga K-EXE/K-GUI oraz stabilnego PdxString; dedykowany Textbox, właściciel/kontekst i wzajemne członkostwo podlegają ponownej kontroli. Adaptery pozostają osobne; Kontynuuj i dokument Twórców nie wchodzą do wspólnego wariantu. Czytnik pobiera zastosowany tekst bez wywołania lokalizatora lub cache tłumaczeń. Pomiar bazowy, instalacja i odbiór użytkownika zakończone28 października, w tym odczyt NVDA i Home/End dokumentu. Źródła dowodów i granice odbioru określa raport właścicielski oraz STATUS.
- Zmiana tego wariantu wymaga przeglądu `read_menu()`, nawigacji i aktywacji menu, gałęzi konta, korzeni/powrotów oraz odbiorców menu w źródle tooltipów. W Twórcach dotyczy prezentacji Wstecz, żądania, ponownej kontroli przed zdarzeniem i ACK powrotu. K-ACTION zachowuje własne wymagania; zgodny podpis nie zastępuje bramek aktywacji.
- [Kandydat93E3: usunięcie powtórzeń](menu-usuniecie-powtorzen-20261028.md) zachowuje ten kontrakt: świeży binder zastępuje dodatkowy obchód typu/rodzica/łańcucha menu, ale D8 Textbox i pierwsza nazwa panelu pozostają osobnymi warunkami. `menu.chain/depths` nadal należą do potwierdzeń aktywacji; brak nowej rodziny podpisu lub zmiany wspólnego czytnika. Testy odbiorców i benchmark opisuje raport; instalacja nadal BE00.
- [Pomiar kosztu i kandydaci do dalszych adapterów](menu-koszt-odczytu-i-dalsze-adaptery-20261028.md): w fixture BE00 odczytuje więcej niż542F; nie jest optymalizacją czasu menu. Publiczne podpisy kolejnych okien wymagają osobnego dowodu +908 i kształtu. Podpis jako rodzeństwo, tekst zagnieżdżony i dane modelu nie stają się wariantem bezpośredniego Textbox.

- [Kompilacja lokalizowanego ciągu GUI](menu-lokalizacja-podpisu-20261024.md) wymaga K-LOCALE:3289220 używa aktywnego lokalizatora przez352D9E0/357C660, a obiekt VT657D1F8 dostarcza wynik przez3289870. Observer zmiany języka ponownie kompiluje źródło. Potwierdzono statykę i4 klucze PL względem archiwum; nie nowy runtime lub ogólny parser lokalizacji. raw_text nie uprawnia do ominięcia tej drogi. Istniejący czytnik menu nadal konsumuje świeży zastosowany tekst, bez wywołania kompilatora.

- Statyczny wariant [podpisu przycisku menu](proba-ck3-menu-offline-20261024.md#przekazanie-podpisu-przycisku-do-dziecka): text trafia przez32929C0 do dedykowanego button+908, dalej do Textbox3C8 (exact VT630BC60). Odbiorcy istniejącego pola: czytnik menu/publicznego tekstu; badanie nie zmienia implementacji. Nie jest to ogólne dziedziczenie atrybutu ani nowy kontrakt wywołań; lokalizację uzupełnia raport powyżej. Setter323AFE0 jest wspólny z edytorami, bez rozszerzenia publicznego zakresu/prywatności.

- Kod: [PdxString](../native/pdx_string.inc),
  [tekst kraju](../native/map_country_public_text.inc),
  [parser tooltipów](../native/tooltip_document.c).
- Dowody: [konsument Twórców](odczyt-tworcy-20261002.md),
  [semantyka pól kraju](panel-kraju-semantyka-pol-20261004.md),
  [formaty Zawartości](wspolna-weryfikacja-zawartosci-20261004.md).
- Wspólny odbiorca poza tooltipami: [opisy Zasad](zasady-gry-wszystkie-zakladki-i-panel-20261015.md)
  używają tt_document_parse. Potwierdzono odczyt Historycznych, ale nie
  osobny pomiar MP. Nieznany format odmawia; nazwy/akapity zachowujemy.
  Body tooltipu i publiczny podpis mają osobne kontrakty.

## K-INPUT

**Własność klawisza, pauza i pozycja prezentacji.** Hook ma wąski zakres,
własność down/up i kolejkę; kontroler sprawdza bieżący kontekst. Pozycja
nawigacji nie jest wyborem kraju, aktywacją zakładki ani zmianą wartości.
Obszary zachowują własne pozycje, a akcja wymaga osobnego świeżego wiązania.

- Kod: navigation_event_with_shift/gate_input_mode/input_allowed/pause_event
  w [rdzeniu](../native/eu5access_inprocess.c),
  [wejście Nowej gry](../native/new_game_input.inc),
  [polityka przypisań](../native/settings_input_policy.h).
- Źródła: [nawigacja w procesie](nawigacja-w-procesie.md),
  [uzgodnienia](uzgodnienia-obslugi.md),
  [incydent klawiatury](../build/reports/settings-input-freeze-50452-20261003.md).
- Granica: SI_INPUT_ACTIONS_ENABLED=0; bez capture/remapu/profili i ogólnej
  osłony klawiatury. Skróty NVDA/systemu i Ctrl+Shift+F12 pozostają dostępne.
  Cztery obszary Zasad mają [osobny tryb wejścia](zasady-gry-wszystkie-zakladki-i-panel-20261015.md).

[Bramka Entera Zasad E136](zasady-enter-bramka-20261018.md) zachowuje
inputlease300ms i własność down/up. Snapshot tylko do diagnozy; nie jest
proofem źródła. OwnedRules/mode0,12 po odmowie dopuszcza wyłącznie normalny
pełny poll bez odtwarzania Entera. Odbiorcy: wspólny hook/worker i Mgr;
pozostałe tryby zachowują dotychczasowe zatrzymanie po notice.

[Potwierdzenie Ustawień panelu19 października](zasady-panel-enter-20261019.md)
rozdziela admission300ms od lokalnego pinu15s przed RPC mowy. Drugi Enter
wymaga własnego fresh300ms i pełnego aktora. Odmowa BUSY/TTL/source lub
zmiana istniejącego pinu nie rozpoczyna zastępczej zapowiedzi ani nowego
terminu. Odbiorcy: Mre/Mrp UI oraz kontroler okna zestawów przez wspólne
wejście panelu; native callback, MRW source i aktor pozostają odrębne.
Stan sprawdzeń i instalacji w STATUS.

## K-HWND

**Właściwy wątek, transport i życie żądania.** Kontrole przed wysłaniem
nie zastępują kontroli na HWND. Token/generacja/serial i rezydentna pamięć
muszą przetrwać timeout do zakończenia callbacka; spóźniony wynik nie daje
prawa do ponowienia działania lub użycia nieaktualnej treści.

- Kod: [transport bazowy](../native/tester_activation.inc),
  [transport tooltipu](../native/tooltip_transport.inc),
  [UI tooltipu](../native/tooltip_hwnd_ui.inc),
  [wątek FrontEnd](../native/tooltip_thread_owner.inc),
  [wątek lobby](../native/tooltip_lobby_thread_owner.inc).
- Dowody: [wątek testera](cancel-ok-i-watek-ghidra-20261001.md),
  [transport tooltipu](../build/reports/tooltip-transport-contract-20261008.md),
  [cała operacja panelu na HWND](../build/reports/tooltip-hwnd-ui-contract-20261009.md),
  [osobny proof lobby](../build/reports/tooltip_engine_lobby-thread-contract-20261009.md).
- Granica: to kilka wariantów kontekstu i transportu; sam primary HWND nie
  dowodzi zgodnego TLS/fazy. Wspólna nazwa „HWND” nie pozwala zamienić tras.
  Limity i receipt/drain bierz z raportu konkretnej operacji.

## K-ACTION

**Pełna operacja i świeży ACK.** Dla przycisku używamy właściwego pełnego
zdarzenia po sprawdzeniu K-GUI/K-MODEL na K-HWND. Bezpośrednia metoda modelu
wymaga osobnego kontraktu, np. rozpoznany wybór kraju. Nie omijamy disabled,
modalności lub etapów gry. Dispatch, void i samo Hide nie potwierdzają skutku.

- Kod/źródła: [menu](aktywacja-menu-ghidra-20261001.md),
  [wybór kraju](wybor-kraju-z-drzewa-20261004.md),
  [aktor Zasad](../native/map_rules_activation.inc) i
  [wejście/powrót Zasad](zasady-gry-punkt-wejscia-20261014.md).
- Kontrprzykład dla wspólnego „Zapisz”: [Mody/DLC](mody-dlc-edycja-20261006.md)
  rozdzielają zlecenie zapisu, trwały plik i
  [Zastosuj/przeładowanie](mody-dlc-zastosuj-20261006.md). Nie łączymy ich ACK.
- Granica: zamknięcie potwierdza właściwy panel i aktualny cel powrotu;
  wyjątki Escape i drugie potwierdzenie określają uzgodnienia danego okna.
  Gotowość lobby nie dowodzi rozpoczęcia kampanii.
- [Guarded Clear przed Select — AEFF](wybor-kraju-i-puste-zasady-20261018.md):
  immutable worker pin dokładnie jednego typowanego row-popupu; worker odmawia
  przy aktywnym UI/issued/publikacji i nie czyta HWND ledgerów ani nie uznaje
  issued za własność. HWND potwierdza idle transportów TT, brak quarantine
  i niedokończonych ledgerów, ACT_EXECUTING identycznego resident requestu.
  Dopiero native3136970 void(context)
  dokładnie raz. Następnie pełny strict target/before od nowa, pierwotny
  deadline, bez starego widgetu po Clear, replay selekcji lub ACK z void Clear.
  Ghidra3136970:14B/323D580:5F1 i niezależne instrukcje opisane w raporcie;
  surowe ciała tylko TEMP. Clear usuwa cały stos, kolejna klatka może go odtworzyć.
  Catch wyłącznie samego Clear ustawia activation_disabled/ttn_native_disabled/
  tt_transport_disabled; bez resetów, cleanup TT lub ponowienia.
  [AEFF853F24E0](../build/reports/lobby-selection-rules-artifact-AEFF853F24E0-20261018.md)
  i [pełny JSON](../build/reports/lobby-selection-rules-artifact-AEFF853F24E0-20261018.json):
  Core Werror, surface728, Select254, actual-Core nav/guard1208, Rules174
  i Rules read-scope64 PASS. Stan instalacji i prób w STATUS;
  native Clear/picker/event oraz NVDA pozostają niepotwierdzone.

## K-LOCALE

**Aktywna lokalizacja oraz własność wyniku formattera.** Aktywna tabela,
transakcja i licznik przeładowania są czym innym niż draft ustawienia języka.
Cache wymaga aktualnego source/model/locale; stempel nie usprawiedliwia
odczytu dawnej treści po odmowie.

- Kod: [tożsamość lokalizacji](../native/map_country_locale.inc),
  [nazwy krajów](../native/map_country_names.inc),
  [nazwy kategorii](../native/map_overview_categories.inc).
- Dowody: [aktywna lokalizacja i nazwy](lazy-nazwy-lokalizacja-20261004.md),
  [kontrakt liczników](podsumowanie-kategorie-kontrakt-20261004.md).
- Granica: native formatter i cleanup na rozpoznanym wątku/ABI, poza K-READ;
  nie zwalniamy borrowed string. Obsługa stempli nie oznacza potwierdzenia
  wszystkich języków — [zależności PL/EN](zaleznosc-od-jezyka-20261005.md) pozostają.

## K-READ

**Krótki zakres zależności czystego odczytu.** RdsScope współdzieli jedną
próbkę powtarzanych zakresów w obrębie pojedynczego odczytu. Każda zależność,
również czytelność, przechodzi dwie końcowe kontrole żywej pamięci.
To nie blokada gry ani gwarancja niezmienności po zakończeniu zakresu.

- Kod: [RdsScope](../native/read_dependency_scope.inc),
  [zakładki](../native/map_country_panel_read_scope.inc),
  [liczniki](../native/map_overview_read_scope.inc),
  [stan Zasad](../native/map_rules_state_read_scope.inc),
  [treść Zasad](../native/map_rules_edit_read_scope.inc),
  [odczyt Zestawów](../native/map_rules_preset_read.inc),
  [lokalny odczyt sortowania/filtra](../native/map_lobby_sort_read_scope.inc).
- Dowody: [źródło tooltipu lobby](../build/reports/tooltip-map-source-contract-20261014.md),
  [zakładki kraju](zakladki-kraju-szybszy-odczyt-20261014.md),
  [liczniki](podsumowanie-szybsze-przygotowanie-licznikow-20261014.md),
  [Zasady](zasady-gry-stabilnosc-odczytu-20261015.md).
- Granica: brak scope przez nativecall, akcję, klatkę, mowę lub kolejny klawisz;
  reentrancy odmawia. Mutacja usuwa wynik. Wyłącznie limit pojemności we
  wskazanych wrapperach pozwala wykonać dawny pełny czytnik od nowa.
  Worker `_sample` nie publikuje wyniku bez finalizacji właściciela scope.
  Datowane porównania czasu/fixtures nie są oceną odczuwalnej szybkości NVDA.

[Wariant Zestawów BFA0](zasady-zestawy-powrot-20261020.md) łączy ten sam
pełny reader/final2 z ograniczonym dokończeniem nieukończonego odczytu po
jawnym BUSY. Każdy zakres kończy się przed kolejną próbą lub aktorem.
Pierwotne 300 ms, owner/source/navigation/tick/generation pozostają przypięte;
nie ma odnowienia lease ani powtórzenia requestu. Odbiorcy: kontroler MRW
i pojedynczy warunek krótszego Sleep w workerze. RDS i pozostałe okna bez
zmiany API. Numeryczny latch natywnego Pick jest osobną diagnostyką odmowy,
bez dodatkowego odczytu lub wywołania gry i bez zmiany K-ACTION.

Wariant K-READ tooltipów: [pure boundary08F8](tooltipy-dziecko-timeout-bind-20261018.md)
wymaga K-GUI/K-MODEL/K-HWND/K-INPUT i strict środowiska. Zmiana
TteOps.read_boundary wpływa na natural nested prepare, guarded transport,
MAP adapter i jawne MapSource *_at_scope; final2 kończy się przed każdą
native call, transport ponawia live guard. NULL legacy bez zmiany,
provisional source nie jest zgodą na akcję lub publikację.

[Wariant wyniku źródła AE34](tooltipy-dziecko-wynik-w-zakresie-20261018.md)
dotyczy wyłącznie frozen MapSource adaptera TTA. Exact TLS/token/epoch
udostępnia wynik pierwszego pełnego proofu w tej samej boundary; wszystkie
game dependencies nadal final2, żywe guardy i owned view/source/label przy
każdym hit. Epoch/poison/finally wykluczają alias, obcy owner i reuse po
nativecall. Body/link/ancestor proofy niezależne; RDS/TteOps/pozostałe
okna bez zmiany API. Odbiorcy: MapReadBoundary, TTA i nowy SourceMemo helper.

## K-BUSY

**Stan przejściowy, utrata źródła i pierwotny termin.** BUSY nie pozwala
czytać starej treści, ale nie musi oznaczać usunięcia kontekstu. Warunki
zachowania pozycji i oczekiwania muszą być opisane dla konkretnego kontrolera.

- Tooltip: [CURRENT/BUSY/CHANGED](../build/reports/tooltip-ui-validation-state-contract-20261008.md),
  publikacja po świeżym proof, [UI na HWND](../build/reports/tooltip-hwnd-ui-contract-20261009.md).
  [Własność producenta CHILD](tooltipy-kontrola-rodzica-podczas-dziecka-20261018.md)
  jest wyłącznie powodem BUSY na workerze, nie proof źródła lub uprawnieniem
  do odczytu/publikacji. Dokładny immutable request pod lockiem; timeout
  nie odnawia zegarów, własność może trwać do drain. HWND nadal pełny proof.
- Zasady: [stabilność](zasady-gry-stabilnosc-odczytu-20261015.md),
  [dokończenie czystego zamiaru](tooltipy-przodkowie-i-odczyt-zasad-20261015.md),
  [kontroler](../native/map_rules_edit_controller.inc). Tylko czysty odczyt
  oczekuje do pierwotnych 300 ms; nowy klawisz zastępuje zamiar. Brak replay
  zmiany, przełączenia strony i powrotu; fokus/pauza/tożsamość anulują.
  [Pierwszy klawisz przy outerBUSY18 października](zasady-gry-pierwszy-klawisz-busy-20261018.md)
  także tworzy zamiar pod pierwotnym tickiem; BUSY bez nowego klawisza
  nie odnawia terminu. Pending/ACK nie przechowuje klawisza. Hook lease
  pozostaje300 ms; poprawka nie zmienia K-READ ani aktora K-ACTION.
- Granica: długie [oczekiwanie Zastosuj](mody-dlc-zastosuj-20261006.md)
  ma odrębny model wyniku. Nie przenosimy jego terminów do wejścia/tooltipów.
  Wspólna klasyfikacja nie oznacza jednego harmonogramu dla wszystkich okien.

Odrębny konsument: [czysty odczyt MLS i filtra](sortowanie-filtry-odczyt-busy-20261018.md).
UNCONFIRMED/BUSY/READY rozróżnia dokładne frame/update contextu od utraty
źródła/modelu/bindingu. BUSY usuwa próbkę i wymaga później pełnego świeżego
proof; nie uprawnia do użycia starej treści. Strict request/aktor/ACK nie
korzystają z tego wariantu. Przygotowanie katalogu zachowuje pierwotny
termin15s. Stan kontrolera, sprawdzeń i instalacji wyłącznie w STATUS.

[Rytm pure-BUSY Zasad E136](zasady-enter-bramka-20261018.md):10ms tylko
przez pierwotne300ms jednej serii; expiry latched do READY/loss/lifetime.
Nie odnawia bramki input, zamiaru czytania,15s potwierdzenia ani aktora.
To harmonogram własnego Mgr/workera, nie zmiana K-READ/K-ACTION.

## K-TOOLTIP

Po sesji59: [wspólny ScrollVBox](tooltipy-escape-zasady-20261020.md#przygotowanie-po-sesji59--przewijany-vbox)
obejmuje exact VT630CA38/applyDB2240 i dowiedzioną delegację do VBox.
Pasywny stamp własnych właściwości czyta wyłącznie zastosowane414/418
albo borrowed pointer408, bez jego pointee i bez wywołań gry. Dziedziczone
3310/3A2F zachowują VBox layout3B0/3E0/400. Odbiorcy: PRE/POST,
hidden read i document_current; model, prywatność, faza i final2 bez zmian.
Nie rozszerza K-ACTION ani pozostałych klas ScrollArea. Statyka Ghidra/
instrukcje nie zastępuje nowego runtime i NVDA; stan odbioru w STATUS.

Po sesji56 (21 października): [czysta publikacja i model BlockList](tooltipy-escape-zasady-20261020.md#przygotowanie-po-sesji56--publikacja-i-wspólny-model-bloków).
Nowy konsument K-READ to completion panelu MAP w dzierżawie HWND:
preflight i cała operacja kontrolera na tymczasowym stosie, jeden pełny
proof źródła, final2, dopiero commit i prywatna mowa poza zakresem.
BUSY zachowuje ticket, nieudana finalizacja zachowuje rodzica i pozycje; aktualny
guard dzierżawy obowiązuje również przy finalizacji. Bez przedłużenia500ms,
memo przez mowę, ponownego bind/Show lub zmiany K-ACTION. K-MODEL:
exact CPdxPtr TitleDesc i BlockList dzielą dowiedzioną reprezentację,
każdy ma własny descriptor/getter/VT/rejestrację typu. TPdxRef osobno;
RTTI/tag nie dopuszcza kolejnych modeli. Pełna Ghidra i instrukcje w TEMP,
fixtures nie zastępują pomiaru i NVDA. Stan kompilacji/instalacji w STATUS.

F27D,21 października: [dalsze oczekiwanie na Remove](tooltipy-escape-zasady-20261020.md#przygotowanie-po-sesji55--f27d)
ma osobny wąski, podwójny odczyt metadanych. Wynik zezwala wyłącznie na
YIELD; nie zastępuje pełnego proofu przed dalszą rejestracją/ARM. Odbiorcy
provider REGISTER/SYNC_PAIR, z nieaktywnym własnym obserwatorem i ledgerem
odd maintenance; bez cache przez oczekiwanie lub nowego K-ACTION.
Właściwość3310/3A2F używa dwóch potwierdzonych układów: UberWidget oraz
VBox/HBox. Exact VT/apply i zastosowany stan, bez pożyczania pól od innych
klas. Odbiorcy natural PRE/POST/hidden/current; final2 bez zmian.

DF4E,21 października: [przygotowanie dziecka](tooltipy-escape-zasady-20261020.md#przygotowanie-po-sesji54--21-października)
jest dodatkowym konsumentem K-READ: jeden tymczasowy Enter MAP w istniejącej
wyłącznej dzierżawie HWND; wiele kontroli rodzica dzieli pełny proof.
Final2 poprzedza commit stosu i udostępnienie staged ticketu; failure
zachowuje rodzica, obszar i pozycje. Zakres kończy się przed mową/drain/post;
transport i aktor wymagają własnych świeżych kontroli, bez pożyczonego memo.
Exact Icon19F/ImageSprite obserwuje zastosowany wskaźnik tekstury, bez
wywoływania ref-counted gettera. Nie rozszerza K-ACTION ani scoped TEXTURE.
Odbiorcy: natural PRE/POST, hidden i current; inne renderery nadal odmawiają.

Rozszerzenie [AD9C](tooltipy-escape-zasady-20261020.md): wspólne zakresy
ARM/SYNC/READ i osobna kontrola końcowa. Final2 snapshotu usuwa gotowość,
wymaga dwóch nowych par i zachowuje pierwotny termin. Odbiorcy:
natural frame/provider/reader oraz publikacja TTA. Osobny konsument
K-RDS/K-ACTION: MGR close admission do300ms; stan POSTED kończy
przygotowanie, odmowa requestu/aktora nie jest ponawiana. NativePick,
modalność i ACK pozostają obowiązkowe.

Wspólny pasywny wariant TitleDescTooltip stampuje wyłącznie
aktywną reprezentację CPdxPtr rozpoznanego descriptor/getter/type/tag2.
Odbiorcy: natural PRE/POST semantic, hidden read i document current.
Nie wywołuje konwersji, nie czyta pointee i nie rozszerza K-ACTION.
2A20 dodaje osobny, dokładny TPdxRef<CReligion>/tag3: pełny ID i typed
slot DB, bez wywołania resolvera/fallbacku lub odczytu treści modelu.
Ponadto exact UberWidget ma pasywny stamp zastosowanego CString dla
potwierdzonych aliasów3310/3A2F. Inne modele/klasy nie pożyczają tych
wariantów. MODEL_ROUTE22 nadal jest diagnostyką odmowy, nie dopuszczeniem.
[Statyka, granice i testy](tooltipy-escape-zasady-20261020.md#celowana-statyka-i-przygotowany-odczyt-po-sesji53).
Nowa treść pozostaje nieodebrana w NVDA; aktualna instalacja w STATUS.

Bieżący czytnik [wspólnych klas7883](tooltipy-wspolne-klasy-20261020.md)
rozpoznaje exact CPdxGuiContainer, także wewnątrz naturalnego prefaba.
Klasa nie zastępuje proofu właściwości/modelu i nie rozszerza K-ACTION.
Gotowość pary PRE/POST poprzedza pełny snapshot; BUSY i terminalna odmowa
czytnika są odrębne. Odbiorcy: natural frame/provider/hidden/current oraz
komunikat TTA. Diagnostyka modelu i renderera nie dopuszcza nieznanej treści.
Audyt klas służy wyszukiwaniu brakujących kontraktów, nie runtime whitelist.

Bieżące rozszerzenie 20 października: [koszt odczytu i powroty](tooltipy-koszt-i-powroty-20261020.md).
Diagnostyczne uzupełnienie [E18C](diagnostyka-szczegolowa-tooltipow-lobby-20261020.md)
wiąże agregaty i odmowy z żądaniem/fazą/zakresem. Final2 i wewnętrzny błąd
pozostają oddzielne. Metadane publicznego identyfikatora, NativePick i
przodków służą wyłącznie diagnostyce; nie rozszerzają K-READ/K-RDS ani
kontraktu dopuszczenia aktywacji. Brak nowego potwierdzonego ABI gry.
K-RDS/K-READ obejmują opt-in MAP `read_once_boundary`: jedna operacja,
dwa końcowe sprawdzenia wszystkich zależności, tymczasowy wynik do final2.
Odbiorcy: natural frame PRE/POST, provider normal→snapshot→normal,
hidden reader i runtime z przodkami. Dołączenie wyłącznie przez zgodny
owner, source, serial, generację, wątek, fazę i epokę; nie przez dowolny
zewnętrzny RDS. PRE/POST wymagają fazy update, ACTOR/WORKER fazy idle.
Memo nie przechodzi przez native call, oczekiwanie ani publikację.
Transport pomija środkowy proof tylko dla jawnie wskazanego providera;
kontrole środowiska i terminu pozostają przy każdym wybudzeniu.
Uzupełnienie21 października po57: [ruch i relokacja](tooltipy-escape-zasady-20261020.md#przygotowanie-po-sesji57--ruch-panelu-i-relokacja-list).
K-READ obejmuje czyste klawisze panelu MAP na tymczasowym stosie, final2
przed pozycją i mową; osobny intent/profil po callback0 nie dziedziczy
danych providera. Enter odnośnika i Escape zachowują własne kontrakty.
Jednorazowa kwalifikacja SYNC może odtworzyć własny wpis po wzroście
tablicy wyłącznie przy tym samym ownerze/liście/logicznym indeksie,
unikalnym ID i pełnym kanonicznym odbiorcy. Same nowe adresy lub RTTI
nie wystarczą. Ordinary PRE/POST i snapshot pozostają ścisłe. Dowód Add
pochodzi z istniejącej pełnej Ghidry i instrukcji; stan NVDA w STATUS.

Po58: [ID list i pojemność zależności](tooltipy-escape-zasady-20261020.md#przygotowanie-po-sesji58--zależności-id-list).
Opt-in RDS dla pakowanych uint64 pamięta i świeżo sprawdza każde ID w obu
final2, bez odczytu przerw/payloadu; adres/rozmiar/krok należą do klucza.
Tylko natural SYNC używa stride48; źródło, zakładki, liczniki, Zasady,
lista/sortowanie i inne wrappery zachowują stride0 i dawny kontrakt.
Limity i ważność zakresu pozostają. To własny format proofu, bez nowego
ABI lub dopuszczenia akcji. Pakowanie przeszło granicę SYNC w sesji59
(max_ranges2000); nie oznacza to jeszcze odczytu całej zagnieżdżonej treści.

Obserwator rozpoznaje jednorazowo append PRE/POST/both, unieważnia poprzednią
epokę i wymaga dwóch nowych par. POST-only nie wymaga ponownej rejestracji
PRE; gdy PRE stracił ostatnią pozycję, nadal obowiązuje Remove/drain/Add.
Inni odbiorcy K-ACTION nie dziedziczą tego cache ani uprawnień.
Stan ukończenia, instalacji i prób wyłącznie w STATUS.

Historyczne uzupełnienie 20 października: [AFAF](stabilizacja-lobby-tooltipy-20261020.md#trafiony-element-mrw-i-kandydat-afaf)
jest nowym konsumentem K-RDS przez istniejący opt-in MAP read_boundary.
Tylko całe czyste `tnp_normal_current` ma wspólny source memo/final2;
żadna rejestracja, bind/Show/Hide, YIELD, callback ani następna klatka
nie dziedziczą scope. Frame identity i nested normal pozostają osobnymi
odczytami. Sześć pól sync diagnozuje kwalifikację/epokę, nie daje zgody na
aktywację lub opublikowanie treści. Stan instalacji i prób w STATUS.

**Świeże źródło, dokument, prywatny prefab i powrót.** Adapter wiąże
wybrany element z rzeczywistym modelem. Wspólny silnik obsługuje rozpoznane
trasy; parser nie otwiera dowolnych słów lub URL jako podpowiedzi.
Brak podpowiedzi, nieobsługiwany format, utrata źródła i timeout są osobne.

[Wariant76DA](stabilizacja-lobby-tooltipy-20261020.md) odtwarza wyłącznie
własny PRE po świeżym, dokładnym append136. K-HWND/idle/source i rezydentny
ledger Remove/drain/Add obowiązują przed kolejną epoką; stare proof/POST
nie są wynikiem. K-BUSY zachowuje pierwotne terminy, bind/Show nie są
ponawiane. Odbiorcy: natural frame/provider/runtime, publiczna odmowa
kontrolera oraz guard wyboru kraju, który blokuje każdą nieparzystą fazę
rejestracji lub niepotwierdzone Add. Profile transportu i ich czytniki mają
osobny issued serial/valid; niedostępny pomiar nie jest proofem odczytu.

- Kod: [adaptery](../native/tooltip_access.inc),
  [źródło lobby](../native/tooltip_map_source.inc),
  [silnik](../native/tooltip_engine.inc),
  [warstwa lobby](../native/tooltip_map_layer.inc),
  [naturalna klatka](../native/tooltip_natural_frame.inc).
- Źródła: [panel i silnik](tooltipy-panel-i-silnik-20261008.md),
  [własny prefab dziecka](tooltipy-dziecko-wlasna-warstwa-20261014.md),
  [granice ścieżki/prywatnego drzewa](tooltipy-przodkowie-i-odczyt-zasad-20261015.md),
  [fatalny witness i gotowość mapy](tooltipy-witness-i-gotowosc-mapy-20261019.md),
  [pierwsza klauzula odmowy listy witness](tooltipy-lista-witness-diagnostyka-20261019.md),
  [ROOT noAction rozpoznanych kontenerów](tooltipy-zrodla-kontenery-20261019.md),
  [indeks szczegółów](api-index.md#tooltipy--panel-i-wspólny-silnik).
- Zakres dowodów: Grafika ma potwierdzony odbiór; root tekst/link Religii
  potwierdził użytkownik. Odczytowa walidacja poprawki dziecka nie dowodzi
  jego body i powrotu Escape. Po awariach ładowania wznowiono D0C4:
  [próba18 października](tooltipy-kontrola-rodzica-podczas-dziecka-20261018.md)
  zakończyła się zamknięciem rodzica podczas CHILD; nowa poprawka wymaga
  próby po instalacji. Alt+T Zasad pozostaje osobną pracą.
  Nie rozszerzamy wyjątku własnego prefaba na obce rodzeństwo lub modalność.

## K-SPEECH

**Aktualna publikacja i prywatność.** Przyjęcie Controller Client nie dowodzi
odsłuchu NVDA. Komunikat nie może ogłaszać skutku, którego nie potwierdzono.
Prywatne wartości formularzy/profilu/zestawów omijają logowanie payloadu;
hasło tylko puste/wypełnione, edytor ES_PASSWORD.

- Kod: load_speech/say w [rdzeniu](../native/eu5access_inprocess.c),
  [UI tooltipu](../native/tooltip_hwnd_ui.inc),
  [panel Zasad](../native/map_rules_panel.inc).
- Źródła: [klawiatura i mowa](api-index.md#klawiatura-i-mowa),
  [publikacja tooltipu](../build/reports/tooltip-hwnd-ui-contract-20261009.md),
  [prywatny odczyt zestawów](zasady-gry-wszystkie-zakladki-i-panel-20261015.md),
  [uzgodnienia](uzgodnienia-obslugi.md).
- Granica: kanały publiczne i prywatne nie stają się jednym loggerem;
  zachowujemy akapity, przerywanie mowy i brak zbędnych prefiksów.
- [Mowa Map/filtra72E8](sortowanie-filtry-odczyt-busy-20261018.md#ocena-nvda-i-poprawka-mowy72e8):
  osobna zapowiedź przygotowania raz na begin, niezależna od READY i błędów.
  Ostrzeżenie Map wymaga ciągłej odmowy500ms; rearm po ciągłej gotowości500ms
  tego samego ownera. Pierwsza odmowa nadal blokuje wejście. Timery/latch
  są wyłącznie stanem komunikatu, nie K-GUI/K-READ proof ani K-ACTION.

## Gdzie zaczynać przy zmianie funkcji

| Obszar | Kontrakty do przeglądu | Wariant i ograniczenie |
| --- | --- | --- |
| Diagnostyczne polecenie MCP | K-EXE, K-GUI, K-INPUT, K-HWND, K-ACTION | [Broker i serwer](mcp-diagnostyka-542f-20261028.md): publiczne menu/Twórcy, osobny bilet sesji i żądania, świeże bramki aktora, jeden odbiorca wyników oraz ACK obu części okna. Timeout/utrata połączenia nie uprawnia do ponowienia akcji. Zwykła DLL nie zależy od MCP; kolejne okno wymaga osobnego adaptera. |
| Otwarcie/zamknięcie okna | K-EXE, K-GUI, K-MODEL, K-INPUT, K-HWND, K-ACTION | [Menu/tester](api-index.md#menu-i-proste-okna); osobny ACK panelu i powrotu. |
| Publiczny podpis przycisku | K-EXE, K-GUI, K-TEXT; K-ACTION/K-HWND przy użyciu w akcji | [Menu ID1–9 i Wstecz Twórców](podpisy-przyciskow-wdrozenie-20261024.md); dedykowany Textbox, świeże członkostwo/kontekst i pełny wynik albo odmowa. Stan wdrożenia i prób w raporcie/STATUS. |
| Dynamiczna lista i pozycja | K-GUI, K-MODEL, K-INPUT, K-TEXT | [Mody/DLC](mody-dlc-edycja-20261006.md), [drzewo](drzewo-krajow-implementacja-20261003.md); ID i własna prezentacja nie aktywują gry. |
| Płaska lista krajów | K-GUI, K-MODEL, K-LOCALE, K-READ; K-HWND dla nazw | [Tryb flat i leniwe nazwy](plaska-lista-krajow-20261018.md); bez geografii, exact member/fullref przy każdym użyciu cache. |
| Geograficzny filtr listy | K-GUI, K-MODEL, K-LOCALE, K-READ, K-INPUT, K-BUSY; K-HWND dla etykiet grup | [Lokalna projekcja](plaska-lista-krajow-20261018.md#filtry-geograficzne) tego samego źródła i geografii drzewa; ordinal nie zastępuje native index, osobny drain GROUPS, brak nowego native filter ABI. |
| Natywne sortowanie krajów | K-GUI, K-MODEL, K-ACTION, K-HWND, K-INPUT, K-READ | [Pięć przycisków i sześć definicji](plaska-lista-krajow-20261018.md#sortowanie); pełny lewy event, świeże członkostwo klucza przy request/ACK/refresh, niezmieniony zbiór i wybrany kraj; invalidacja cache od post. |
| Wybór kraju przy popupie wiersza | K-EXE, K-GUI, K-MODEL, K-ACTION, K-HWND, K-INPUT, K-BUSY | [Guarded Clear z AEFF](wybor-kraju-i-puste-zasady-20261018.md); sole typed popup, unique cached membership/fresh member, immutable pin, TT transport/ledger idle i ten sam executing request; potem cały strict od nowa, bez replay/ACK z Clear. Stan instalacji i prób w STATUS. |
| Jawne opuszczenie Listy krajów | K-EXE, K-GUI, K-MODEL, K-ACTION, K-HWND, K-INPUT, K-READ | [Oddzielny Close](tooltipy-brak-oferty-20261018.md): exact OPEN/header przy admission/HWND; ACK fizycznego CLOSED z owner/list/wyborem i strict jest niezależny od starego cache. Pełne nowe źródło po ukryciu i końcowy proof przed commit; bez podmiany headera w starych members/names. AlreadyClosed lokalnie, zero eventów. Pierwotny tick/gen/8s, brak replay; globalny tooltip strict bez rozszerzenia. |
| Własne okno zestawów Zasad | K-GUI, K-MODEL, K-ACTION, K-HWND, K-READ, K-BUSY | [Kontrakt](zasady-presety-kontrakty-20261018.md); prywatny wariant tylko dla exact game_rules_preset, reciprocal path512, TNC/double/final2. V43b wykazał pokazane okno poza modalvector, z jednym exacthidden. Surface świeżo potwierdza zawartość listy i zachowuje focus/capture/counts/path/roots; hover110 nie jest uprawnieniem klawiatury. NativePick/Mode/blocked/event12/13 bez zmian. Odbiorcy MRW read/request/actor/ACK/return; zwykły mp_snapshot i inni konsumenci110 bez rozszerzeń. Stopka8 tylko root18/shown0; edycja/zapis nadal niepodłączone. |
| Nazwa z natywnego formattera | K-MODEL, K-LOCALE, K-HWND, K-TEXT | [Nazwy](lazy-nazwy-lokalizacja-20261004.md); osobne ABI/cleanup, brak scope przez wywołanie. |
| Szybszy odczyt | K-GUI, K-MODEL, K-READ; K-TEXT dla dokumentu | [Zakładki](zakladki-kraju-szybszy-odczyt-20261014.md) i [liczniki](podsumowanie-szybsze-przygotowanie-licznikow-20261014.md); zachować wszystkie warunki. |
| Zasady gry | K-GUI, K-MODEL, K-TEXT, K-INPUT, K-READ, K-BUSY, K-SPEECH; K-HWND/K-ACTION przy zmianie | [Odczyt](zasady-gry-wszystkie-zakladki-i-panel-20261015.md), [Ironman/reset i lobby SP](zasady-aktywne-ustawienia-kontrakty-20261018.md), [pusty pin i otwarcie z AEFF](wybor-kraju-i-puste-zasady-20261018.md); osobny opening-only NativePick, bez wyjątku read/edit/close i bez uogólnienia SP na MP. Stan instalacji i prób w STATUS. |
| Tooltip i odnośnik | K-TOOLTIP i jego zależności, K-SPEECH | [Uzgodnienia](uzgodnienia-obslugi.md#tooltipy--uzgodniony-panel-i-zagnieżdżenia); osobno root, dziecko i powrót. |
| Zapis/Zastosuj | K-ACTION, K-BUSY i kontrakt konkretnego modelu | [Mody/DLC](mody-dlc-zastosuj-20261006.md); dispatch, trwały plik i przeładowanie to różne dowody. |

## Otwarte granice i utrzymanie

- Nie powstał uniwersalny resolver modeli, predykat widoczności ani dispatcher
  dla dowolnego okna. Współdzielenie kolejnego wariantu wymaga jego dowodów.
- Nie ma pełnego procesu automatycznego dostosowania do nowego EXE. RTTI
  i odnalezione adresy są elementem badania; nie zastępują wersji/ABI/runtime.
- CMM ma [wyłącznie analizę skryptową](ustawienia-modow-cmm-20261007.md),
  nie dziedziczy aktywacji natywnych Ustawień. Remap/capture pozostają wyłączone.
- Przy zmianie wspólnej gwarancji przejdź od jej wiersza przez odbiorców,
  sprawdź implementacje, a następnie dobierz konieczne sprawdzenia. Nie
  uruchamiaj wszystkich historycznych prób ani nie podnoś zakresu potwierdzenia.
- Nowy odbiorca, wariant lub zmieniona granica wymagają aktualizacji tej mapy
  i wpisu API. Szczegółowe RVA, fixtures i pomiary pozostają w raportach,
  instalacja i jedna następna czynność w STATUS.

## Tester DB67 — odbiorcy poprawki z 12 listopada

Bieżące rozszerzenie: [dokument Twórców i dodatki menu](tworcy-menu-odczyt-db67-20261112.md).
K-EXE/K-GUI/K-TEXT → zachowane źródło dokumentu i wiersze → worker/klawiatura;
osobny publiczny GUI konta → prywatna mowa, bez SDK i wartości w diagnostyce.
Kontynuuj/Mods są odczytowe, version_label ma guard schowka. Stan aktywacji
nie wynika z tego odczytu. K-GUI/K-ACTION → exact pojedynczy własny tooltip
1CC → dotychczasowy aktor Twórcy/Wstecz; NativePick nadal bada oba rooty
tooltipów i główny cel. Nie zmieniono kontekstu testera ani innych akcji.
Szczegóły, limity i rozdzielenie runtime/fixtures/NVDA mają jednego właściciela.

[Kontrakt właścicielski](tester-db67-20261112.md): czytnik/binder testera →
kontroler HWND → worker/klawiatura → ACK obu korzeni i menu. Wspólny picker
ma dodatkowe exact warianty Icon, Window z pustą maską oraz Textbox bez spanów
akcji. Odbiorcy: dotychczasowe aktywacje Twórcy/Wstecz i nowy OK; zakres
predykatów rozszerzono metadanymi bez tekstu i bez wektorów glifów.
Nie rozszerza to listy dostępnych okien ani starego kontrolera C0DB.

Poprawka55BC: [niezależne korzenie tooltipów](tester-db67-20261112.md#odmowa-ok-w-d72f-i-poprawka-55bc)
wiąże wspólny reader geometrii dla menu/Twórców i testera. Template dziecka
nie oznacza zasłonięcia; oba NativePick muszą zwrócićNULL przed trafieniem
własnego celu. Reader nie odczytuje treści tooltipu. Stan DLL po odmowie
ma osobne metadane; nie wolno automatycznie zdejmować latch lub ponawiać akcji.

PoprawkaBBFD: [FlowContainer w preflighcie](tworcy-odmowa-db67-20261112.md)
dodaje exact rodzinę Widget0/slot58=90C8E90 do rozpoznawania grafu i cache.
Odbiorcy: punktowy picker testera oraz menu/Twórców; bez nowej aktywacji
lub odczytu treści. Model transformacji w sondzie nie zastępuje NativePick
ani ACK DLL. Nieznane typy, zmienione sloty i wymuszone nieznane gałęzie
pozostają odmową; szczegóły i granice pomiaru w jednym raporcie właścicielskim.

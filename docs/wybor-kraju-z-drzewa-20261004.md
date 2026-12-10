# Wybór kraju z drzewa — 4 października 2026

## Zakres i uzgodnienie

Przed instalacją poprawki listy użytkownik poprosił o Enter wybierający kraj,
odczyt pojawiających się informacji i powrót do drzewa, aby zwiększyć zakres
jednej próby przy długim ładowaniu EU5. Następnie potwierdził, że OCR nie
pozwala wybrać kraju, i dopuścił teraz sam wybór, jeżeli brak tego pomiaru
uniemożliwia wiarygodny czytnik informacji. Odczyt informacji odkładamy do
pomiaru już wybranego kraju, bez implementowania na podstawie ukrytego GUI.
Przejście do rozpoczęcia kampanii nie jest częścią tego etapu.

## Pochodzenie i korekta kontraktu

Zgodny EXE SHA256 C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF.
Instalacja Steam nadal binaries eu5.exe, build24187685. Ghidra12.1.4 używa
istniejącego projektu TEMP; bez importu gry do workspace i pełnej autoanalizy.

- `build/reports/map-country-selection-ghidra-20261003.txt`: pełne724AF0,
  BC4DF0,3855430,743780. Niezależne instructions w wcześniejszym kontrakcie
  geography-selection. Native API: void(CCountry*), powrót void nie dowodzi
  powodzenia. Nie fabrykujemy compiled-row/Any argumentów.
- `map-country-provider-dispatch-ghidra-20261003.txt`: pełny provider oraz
  dispatcher2C44AC0, niezależnie potwierdzona komenda597 i osobna droga
  rozpoczęcia kampanii. Gfx597 jest kolejkowany BD3A10 i pomijany przez
  odbiorcęBD3B10; dispatcher obsługuje też standardową logikę i observery.
  Nie zastępujemy ani nie omijamy tego zdarzenia.
- **Ważna korekta**: domyślny16B raw odczyt3828EC0 kończył się przed
  instrukcjąADD. Pełny leaf15B kończy się3828ED4: provider to
  PTR[PTR[global7601780]+108] **+21DF8**. Potwierdzone Ghidrą i pełnymi
  `map-country-provider-resolve-complete-instructions-20261003.txt`.
- Actual liveVT65FBB28/virtual8=38AA340 jest **CCountryManager**, RTTI8037F00,
  offset0. Nie jest wrapperCCountry65FB3A0. Funkcja38AA340 ignoruje this i
  przekazuje pełne EDX do7453B0; nie czyta provider+8. Instrukcje
  `map-playable-provider-resolve-instructions-20261004.txt`, celowana Ghidra
  `map-country-actual-provider-ghidra-20261004.txt`. Wczesne błędne
  backing_is_country_db0 było skutkiem zastosowania niewłaściwego wrappera,
  nie awarią native providera. Intermediate9856 nie został zainstalowany.
- 7453B0/745470: globalCountryDB83B3E58, VT65E5DF8, array30/count3C,
  slotstride16/PTR+8, wymagane pełne Country+10==DWORDref. Fallback8354508
  wykluczony. Ref0 legalny; UINTMAX invalid. Nie skracamy generation bits.
- ŚwiatCMapGraphics VT640ED08 i bazaCJominiMapGraphics mają PMD{0,-1,0}:
  actual cast zachowuje pointer. Przed nativeSelect sprawdzamy typedworld,
  niezerowy czytelny world+20B8 i byte45. Native kod zakłada tę obecność;
  nie wolno liczyć na sam późniejszy handler wyjątku.

## Implementacja i wynik

`native/map_country_select.inc` ma oddzielny statyczny mailbox w przypiętej
DLL, kopie dokumentu/nagłówka/pełnego membera i serial. Worker wysyła żądanie
z tick rzeczywistego Entera; nie woła getterów ani selekcji. Transport ma
ten sam token, generation, deadline500ms, właściwy HWND, fokus i pauzę.

Na HWND ponowione: knownopen lista+strictsource, model/handler, member,
CountryDB/fullref, world i provider. Proste state3228 2/3 i state3220!=1
uzupełniają, a nie zastępują rzeczywisty predykat3855430 zwracający AL/BOOL8.
Pełny724AF0 wywołany najwyżej raz dla pojedynczego żądania. Brak ACK po
wywołaniu ma osobny wynik; nie prowadzi do retry. Wyjątek wyłącza aktywację
do następnego startu. Brak nativeTab/Enter, clicków, WarpCursor i Ready.

ACK: ten sam LobbyView+68provider/+70fullDWORD → actual CCountryManager
resolve → świeżyDBslot → dokładnie żądany Country, tej samej sesji mapy.
UI powtarza currentselection przed zapowiedzią; void nie jest sukcesem.
UI pozostawia drzewo/source/caption/rows oraz selected/expanded. Enter
na grupie podaje instrukcję Prawa; Escape wraca do kontrolek mapy i nie
cofa bieżącego kraju. Nie powstaje jeszcze widok informacji kraju.

Początkowy przebieg select100/UI76/transport1464 PASS z jawnymi native
substitutes i własnym messageHWND. Po żywej korekcie providera powtórzono
wyłącznie zmieniony selectfixture: **107 PASS**, razem aktualne1647.
Core/ProductionProbe Werror. Końcowy RPM w PID5696: provider1/world1/
identity1/source1714/kind2/state0/stable1/nativecalls0; predykat nie był
wykonywany, więc ten pomiar nie dowodzi playability ani nativeSelect.
Core61F93224681C5D4D178D43910DC9628C96DB980070206B3914A871C85461F9F9
zainstalowany po zamknięciu/zeroEU5/exactEXE/manifest4. Zweryfikowana kopia
F88+manifestu20261004-000706-743. Pin/CheckOnly PASS. Nowa jednorazowa
terminalowa zgoda bez prefix: PID33044/creation134355391246036178,
22:12:04.6036178UTC (4października00:12Warszawa). Próba NVDA w toku.
Fixtures nie dowodzą działania nativeSelect w EU5 ani odsłuchu NVDA.

Ponowiony za zgodą użytkownika tree-only PID5696/creation134355349855397631:
1625nodes/stable1/nativecalls0/privatepayloads0/heapscan0. Brak selected
provider/fullrefFFFFFFFF, panel `lobby_left_panel` ukryty. Historyczne ścieżki
publicznych tekstów i pięciu zakładek są kandydatami przyszłego czytnika;
nie potwierdzają widocznego opisu ani domyślnej zakładki po wyborze.

## Próba po instalacji

Lista krajów Enter → rzeczywista lista i własne drzewo. Prawa rozwija
kontynent, Dół wybiera podkontynent, Prawa rozwija, Dół wybiera kraj.
Enter ma powiedzieć „Wybrano kraj: …” dopiero po ACK. Strzałki dalej
przeglądają to samo drzewo, Lewa wraca do grupy. Pozostawić wybrany kraj
do odczytowego pomiaru publicznego panelu, bez rozpoczęcia kampanii.

Nie instalować przed zamknięciem gry, zeroEU5/exactEXE/manifest4 i kopiąF88.
Każdy assistant start wymaga świeżej jednorazowej terminalowej zgody,
bez prefix. Odczyt szczegółów i ich osobna prezentacja będą kolejnym etapem.

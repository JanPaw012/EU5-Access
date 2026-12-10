# Mody i DLC — edycja zestawów, 6 października 2026

## Zakres i stan

Zlecenie obejmuje wybór istniejącego zestawu, utworzenie nowego,
przełączanie DLC i modów oraz Zapisz. Zainstalowano Core4C42; użytkownik
potwierdził tworzenie/wybór zestawu, przełączanie DLC, dwie listy modów,
dodawanie/usuwanie, odczyt kolejności i komunikat Zapisz. Odczyt pliku
potwierdził utrwalenie nowego zestawu i zmian DLC. Zastosuj/pobieranie, zmiana nazwy i
usunięcie istniejącego zestawu nie są udostępnione.

Cztery obszary zachowano: Zestaw, DLC, Mody, Przyciski panelu.
Tab/Shift+Tab zmienia obszar, Góra/Dół/Home/End pozycję. W Zestawie:
Home → Enter otwiera własną standardową listę Windows; End → Góra →
Enter edytor nazwy; End → Enter rzeczywisty Utwórz zestaw. Enter
zapisuje edytor, Escape anuluje. Zapis pola nie tworzy zestawu.
Utworzenie zmienia draft i wybiera nowy zestaw, bez zapisu pliku.
W rozwiniętych DLC/Modach Enter albo Spacja przełącza wybrany wpis.
Mody mają dwie listy: Wybrane w kolejności wczytywania, potem Dostępne.
W Przyciski panelu Home → Enter uruchamia rzeczywisty Zapisz.
Zastosuj pozostaje odczytowy. Zamknięcie nie uruchamia zapisu/zastosowania.

Edytory i native operacje działają na wątku HWND wewnątrz DLL.
Nie ma stałego pomocnika, generowania klawiszy ani OCR. Nazwa nowego
zestawu jest prywatna: edytor/pamięć/mowa, bez wartości w naszych logach.

## Źródła i wiązania

EXE instalacji: SHA256
C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF.
Badano zainstalowany game/main_menu/gui/mods_gui/mods_gui.gui,
celowane funkcje Ghidry12.1.4 w istniejącym projekcie TEMP oraz
instrukcje Capstone i runtime PID49364/creation134357762900979542.
Nie kopiowano EXE ani zdekompilowanych ciał funkcji do workspace.
Raporty dekompilacji pozostają w TEMP/eu5-ghidra-static;
własne raporty instrukcji są w build/reports/dlc-edit-*.txt.

- CModsGui167: wybrany frontend ID+FC, playsets+C0 strideA8/ID+68;
  backend+C0 stride70/ID+1C, aktywny ID+F0. LocalMod168 ma **ID+50**,
  nie +0: getter27572E0. Wybrane wpisy modów: ptrvec+28,
  VT6507EC0, ModID+18 i PlaysetID+20, konstruktor2B7C540.
- DLC: pełne zdarzenie rzeczywistego przycisku, wrapper2B81620,
  zależność101. Mod: wrapper2B80C70, zależności168/167,
  getter LocalMod.Id27572E0 i ActivePlayset2B7F960.
- Utwórz: dwa callbacki tej samej primary action. CreatePlayset2B7F6A0
  oraz ClearEditBox316B9F0. Oba mają jeden publiczny literal
  create_playset_editbox i FindChild3104300 z AccessParent31041D0;
  pierwszy także GetText316BA10. Kompaktowe nested nodes mają96 bajtów,
  nie nagłówek root expression. W pierwszej walidacji pominięto literal;
  pomiar wykrył odmowę i poprawkę sprawdzono przed instalacją.
- Widoczne pole jest VT656DE80, nazwane create_playset_editbox i
  rzeczywistym rodzeństwem zweryfikowanego przycisku. Ukryta kopia
  pola w innym formularzu jest wykluczona. Setter323AFE0 i
  getter3163500: VT+248/+260; getter wybiera+3C8/+520 według byte54B.
  Setter zachowuje natywną walidację i powiadomienie zmiany tekstu.
- Własna lista wyboru nie aktywuje ukrytych wierszy natywnego dropdownu.
  Używa osobno potwierdzonych metod SetSelectedId2B7A820, następnie
  SetActiveId2B7A700 w kolejności rzeczywistej primary action wiersza.
  IsEditable2B7E720 dopuszcza backend ID różne od zastrzeżonego1;
  InteractionsAllowed2B7A850 wymaga controller+148=0. Własna lista
  wymaga zgodnych, unikalnych ID frontend/backend, tych samych danych
  przed i po edytorze, świeżego fokusu/modelu i testu zasłonięcia.
- Zapisz: pełne native zdarzenie wrapper2B7FF40 → SavePlayset2B7AE40.
  Ta metoda może otworzyć osobne ostrzeżenie, którego nie potwierdzamy
  automatycznie. Save2B7B090 → backend2F041F0 → job2F15C40.
  Controller+14A jest stanem panelu, **nie dowodem zapisu na dysku**.
  Create2B7A8E0 → backend2F06FC0/2F074B0 tworzy draft;
  wywołanie2F0EA00 aktualizuje tekst statusu, nie zapisuje pliku.

Każda aktywacja wymaga świeżego panelu, typowanego celu, widoczności,
aktywności, przodków, modalności i fokusu, pełnej niezmienionej primary
action oraz engine picker. Brak danych daje odmowę, bez automatycznej
próby ponownej. Wynik przełączenia wymaga zmiany typed boolean tego
samego wpisu; utworzenie nowego ID, nazwy i aktywnego zestawu;
wybór zgodnego selected/active ID. Zapis zapowiada tylko zlecenie grze,
bez twierdzenia o trwałym sukcesie. Plik playsets.json wymaga niezależnego
sprawdzenia po świadomym zapisie w próbie użytkownika.

## Powrót menu po testerze

W pierwszej próbie PID12368 stary snapshot jednego korzenia pozostawał
po dołączeniu drugiego. Czytnik wczytywania zatrzymywał przebieg przed
odświeżeniem menu. W CoreFCD0 kontrolę zmiany korzeni przeniesiono
przed czytniki frontend: unieważnia snapshot i wraca do odkrywania.
Nie zmieniono pauzy proxy2s, wąskich odczytów60s ani nie dodano helpera.
583 sprawdzenia PASS; użytkownik w PID49364 potwierdził powrót menu
po OK testera i otwarcie Mody i DLC. To potwierdzenie tej sesji.

FCD0 SHA256:
FCD0303652130D21627587D50D0D4F6707BCD46879CE1FE55D21C8E2261A559C.
Zachowana build/EU5AccessCore.FCD0-root-refresh.dll;
kopia EB4A/manifestu build/inprocess-backups/20261006-180325-740/.
Launcher05 wykorzystany, nie wolno go ponawiać.

## Sprawdzenia i niewiadome

Końcowy przebieg po poprawce argumentu: DLC110 + nawigacja583 +
transport1982 = **2675 PASS**; kompilacja Core/probe Wall/Wextra/Werror.
Fixtures sprawdzają m.in. odmowy niezgodnych callbacków/argumentów,
celów i ID, kopię payloadu sześciu operacji oraz pojedynczy transport
na właściwy wątek. Bez EU5/NVDA i bez native akcji gry.
Po zmianie samego komunikatu zapisu kompilowana jest tylko Core.

Odczyt produkcyjny PID49364: dokument gotowy, para pola/przycisku,
pełne wiązania Utwórz i Zapisz oraz wszystkich3 DLC/3 modów potwierdzone.
build/reports/dlc-edit-bindings-49364-20261006.txt, calls0.
Natywna lista zestawów była otwarta; dlatego surface/event_state0 jest
oczekiwaną odmową modalności, nie zgodą na omijanie dropdownu.
Użytkownik nie mógł pewnie zamknąć samej listy OCR; nie wymagamy tego
do dalszej pracy. W następnej DLL wybór otwiera własną listę Windows.

Historyczny plan przed instalacją B281: edytor/lista, tworzenie, obie zmiany stanów,
rzeczywisty zapis i ewentualne osobne ostrzeżenie. Nie stosować modów
ani uruchamiać pobierania w tej próbie. Instalacja wymaga świeżego
sprawdzenia zamkniętej EU5, EXE/manifestu4 i kopii do wycofania.

## Instalacja i rozpoczęta próba

B281 SHA256:
B2812DB96460D40C993D78C969FA65406B48A94D0F6A75FD4151D106243E168E.
Zachowana build/EU5AccessCore.B281-dlc-mods-edit.dll. Update-InProcessCore
sprawdził zamkniętą EU5, dokładny EXE i manifest4; kopia FCD0/manifestu
build/inprocess-backups/20261006-185420-826/. Pierwsza próba w sandboxie
odmówiła zapisu instalacji; ponowienie za zgodą terminalową zakończyło
się poprawnie z weryfikacją hashów. Pozostałe trzy pliki bez zmian.

Jednorazowy launcher06 sprawdzony -CheckOnly, potem zatwierdzony w
osobnym oknie zgody terminalowej, bez prefix_rule. PID4612,
creation134357793701300303, startUTC2026-10-06T16:56:10.1300303Z.
Brak helpera. Użytkownik potwierdził: „Utworzenie i wybór nowego zestawu
działają”. Log wskazuje edytor z result10, jedno native Utwórz na
wątku48176 i ACK kind5 po75ms, następnie dwie operacje własnego edytora
z result10. Nie ma wartości nazwy. Przełączanie i zapis są w próbie.
Przed próbą zapisany playsets.json miał jeden zestaw;
SHA2562C6B515515E7E37D85A3721139B756A14B27105061A716E2A2282A6AF191FDDD.
Nazwy z konfiguracji nie są zapisywane do raportu.
[Sonda pliku](../tools/Read-EU5PlaysetFileEvidence.ps1) odczytuje tylko
ograniczony plik JSON i emituje hash, liczby oraz stany, bez nazw lub
zawartości modów. Raport początkowy: dlc-edit-playset-file-before-20261006.txt.
Odczyt po akcji użytkownika nie zastępuje prób zmian draftu z NVDA.

## Poprawka po dodaniu moda i dwie listy

Użytkownik w PID4612 potwierdził tworzenie/wybór zestawu i przełączanie
DLC. Dodanie moda wykonało native callback, lecz reader przerwał
nawigację i uniemożliwił próbę Zapisz. Odczyt stage60203 potwierdził
LocalMods3, widoczne LocalMod2 i wybrany ModsPlaysetEntry1 (ModID10,
PlaysetID13). Plik playsets.json pozostał bez zmian; Zapisz nie uruchomiono.

Na polecenie użytkownika obszar Mody ma teraz dwie odrębne listy:
Wybrane mody w rzeczywistej kolejności wczytywania, Dostępne mody
spoza zestawu. Zachowano wspólny natywny nagłówek rozwinięcia.
Prawa na nagłówku listy wchodzi na pierwszy wpis; Lewa wraca do niego,
następna do nagłówka Mody. Po dodaniu/usunięciu wybór podąża za tym
samym ModID do drugiej listy. Usuwanie i dodawanie wymagają świeżego
pełnego zdarzenia primary checkboxa, bez użycia right-click karty.

Nowe kontrakty: CPdxPtr102 descriptor75F33E0/extractor2B817D0;
ModsPlaysetEntry VT6507EC0, owner+10, ModID+18, kolejność zero-based+1C,
PlaysetID+20. ModifiableMods2B80AD0 wskazuje playset+28; GetLoadOrder
2B81080 zwraca+1C. Kolejność prezentacji oparta na tym polu i kontroli
unikalnych, ciągłych pozycji; nie na BFS ani nazwie. Name TEXT jest
rzeczywistym rodzeństwem checkboxa w hbox karty, z tym samym modelem;
osobny TEXT kolejności nie staje się dodatkowym wpisem.

Remove:2B80C90/type102, deps102/102, nested Id1107200 (+18), receiver
Playset2B81440 (owner+10 i ID+20), native2B7E800 →backend2F03160 oraz
odświeżenie2B7E850. Entry musi należeć do aktualnego ptrvec i zestawu;
model ani dawna nazwa nie zastępują bramek disabled/modalności/pickera.
ACK porównuje ID i świeże członkostwo, ponieważ zmienia się typ/adres GUI.
Nie dodano zmiany kolejności ani zastosowania modów.

Źródła: zainstalowany GUI, celowana Ghidra12.1.4 w istniejącym TEMP:
dlc-edit-remove-correct-20261006.txt i dlc-edit-load-order-20261006.txt;
własne instrukcje dlc-edit-remove-complete-20261006.txt oraz
dlc-edit-load-order-instructions-20261006.txt. Wcześniejszy cel3127200
był pomylonym adresem i nie stanowi dowodu Id; właściwy1107200 został
oddzielnie sprawdzony instrukcjami i Ghidrą. Ciała dekompilacji pozostały
w TEMP, bez plików gry w workspace.

Końcowy przebieg: DLC138/nawigacja583/transport1982 =2703 PASS.
Produkcja PID4612 potwierdziła loaded1/stage0, wszystkie nazwy obu list,
wybrany1/dostępne2, numer1 oraz pełne wiązania3 DLC/3 modów i
Utwórz/Zapisz, bez akcji gry. Raport dlc-edit-two-lists-4612-20261006.txt.
Core4C42 SHA2564C423D81DE6A504E14A00D4D01AC8AC07E9FCB92E7C9D3833868257044F56EFB
została zainstalowana po świeżej kontroli zamkniętej EU5, EXE i manifestu4.
Kopia B281/manifestu: build/inprocess-backups/20261006-192348-810/.
Launcher07 -CheckOnly potwierdził bramki, potem nowa jednorazowa zgoda
terminalowa uruchomiła PID48796/creation134357812826392540,
startUTC2026-10-06T17:28:02.6392540Z. Bez prefix_rule/helpera.
Poprzedni nowy zestaw nie był zapisany: przed tą próbą plik nadal miał
jeden zestaw,0 modów i ten sam hash2C6B5155…FDDD. Wynik próby dwóch
list/dodania/usunięcia i zapisu w tej sesji jest opisany poniżej.

Użytkownik w PID48796 potwierdził: „Obie listy, dodawanie i usuwanie
modów oraz odczyt kolejności wczytywania działają bez blokowania
nawigacji”. Ocena dotyczy tej sesji z NVDA; wynik osobnej próby Zapisz
opisany poniżej. Nie ma potrzeby ponawiać udanych prób list, utworzenia
lub wyboru zestawu tylko dla potwierdzenia.

## Zapis potwierdzony w tej samej próbie

Użytkownik: „Otrzymałem komunikat o zleconym zapisie”. Log własny
social-profile-activation-48796-20261006-173434.txt potwierdził jedno
native Zapisz token15 na HWND/thread5128 o17:34:03.576UTC, ACK kind6
po78ms. Nie uruchomiono Zastosuj; nie wystąpiła zgłoszona odmowa ani
potrzeba obsługi osobnego ostrzeżenia.

Odczyt pliku playsets.json potwierdził trwałą zmianę485→1273 bajty,
1→2 zestawy. Nowy zapisany zestaw ma3 wpisy modów. Poprzedni zestaw
ma nadal0 modów, a liczba włączonych DLC wzrosła3→4. Plik obejmuje
cztery DLC, w tym wspólny niewystawiony jako jedna z trzech publicznych
pozycji panelu. Nazwy i payloady modów nie są emitowane przez sondę.
SHA256 po zapisie BE19C815A35AF98638717F794FDECB3ACF22B894EE13F49B2838F45DFBF46210;
raport dlc-edit-two-lists-file-after-20261006.txt.

Pierwszy weryfikator odrzucił brak isActive w nowym rekordzie. Odczyt
samych kluczy/typów wykazał poprawny JSON z pominiętym polem; sonda
raportuje teraz active_present0/active-1, bez przyjmowania logicznego
defaultu. Analogicznie nieobecny boolean DLC jest raportowany osobno.
Po tej poprawce wykonano jeden ponowny odczyt rzeczywistego pliku;
DLL i jej testów nie zmieniano. Potwierdzenie zapisu wynika ze zmiany
pliku i obecności nowego zestawu, nie z samego+14A lub komunikatu.

Końcowa sonda dlc-edit-two-lists-final-48796-20261006.txt potwierdziła
loaded1/stage0, pełne wiązania i wszystkie pozycje gotowego dokumentu
po zapisie. Wybrany w tym momencie zestaw ID17 miał0 modów i3
dostępne; nie utożsamiać go z nowym zapisanym zestawem tylko na
podstawie pozycji w pliku. Nie próbowano odtworzenia po restarcie,
zastosowania modów ani ostrzeżenia innego zestawu. Kolejność jest
odczytywana, jej zmiana nie została zlecona. Gra może nadal działać;
każda wymiana wymaga świeżej kontroli procesu, każdy start nowej zgody.

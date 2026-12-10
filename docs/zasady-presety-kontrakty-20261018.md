# Zestawy zasad: okno, edytor i granice kontraktu — 18 października 2026

Dotyczy EXE SHA256 `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.
Nie rozpoczęto kampanii, nie zapisano zestawu ani nie wywołano akcji natywnych
w ramach opisanych sond. Nazwy użytkownika i treść edytora nie trafiają do
raportów. Poniższe przygotowanie nie jest potwierdzeniem działania nowej DLL
ani aktywnego okna w NVDA.

## Aktywne okno — pierwsza obserwacja 19 października

Na7D02/start43 użytkownik wykonał minimalne otwarcie i zgłosił, że okno jest
otwierane. [Świeże własne logi](../build/reports/rules-activation-evidence-33608-134368397705827362-7D02-20261019-v43-20261018-235702-6400440.txt)
potwierdzają przed/po EXE/manifest4/pliki4/loadedCore oraz token23/id118
dispatched78ms. Brak ACK otwarcia; dispatch nie zastępuje źródła.
Pierwszy odczyt tych logów w piaskownicy odmówił session mismatch; po
eskalacji dokładna ta sama sesja33608/creation134368397705827362 przeszła.
Nie była to utrata sesji lub nowe uruchomienie gry.

[Sonda aktywna V43](../build/reports/rules-preset-active-metadata-33608-134368397705827362-7D02-20261019-v43-20261018-235516-0542995.txt)
zachowała dokładne piny7D02 i świeże kontrole przed/po. Osiem ograniczonych
prób dało coherent0: siedem odmów106 przy active_map po udanym discovery/
MgrView/typed layout ze shown1 oraz jeden viewBUSY. Łącznie328ms,
7448RPM/91662bajty. Są to obserwacje częściowe; final2 pełnego źródła nie
zaszło. Reason5 to samplerFALSE bez dokładniejszej przyczyny, nie błąd
konkretnego pola zależności. Edytor/adapter nie zostały osiągnięte.

Sonda ma wyłącznie QUERY/VM_READ/SYNCHRONIZE, limit15s/3M/96MiB i nie czyta
nazw, pola edytora lub closure payload+18..147. Discovery nie jest
publikowanym MapDocument. Alias zwykłego snapshotu zawsze odmawia; aktywny
MRW wymaga osobnego całego proof. Foreground stub diagnostyczny jest jawny
(foreground_proof0), bez prawa aktywacji. Pierwszą kompilację zatrzymał
Werror misleading-indentation w module loop; dodano tylko klamry, kolejna
kompilacja przeszła. Wszystkie logi i provenance zachowano osobno.

Odrębny [V43b](../build/reports/rules-preset-active-metadata-33608-134368397705827362-7D02-20261019-v43b-20261019-000811-8302139.txt)
rozdzielił odmowę106. Dwie spójne obserwacje z final2 potwierdziły stage207:
modal vector capacity1/count1, preset_matches0/hidden_matches1. Jedyny wpis
to dokładny JominiMultiplayerEndPreparationConfirmation, VT6315CE8,
flags40B8, ten sam context/parent-layer i unikalne członkostwo. Wszystkie
sześć porównań anchor przed tą bramką zgodne (mask63/63). Nie odczytano
późniejszych controls/Vars-list ani pól edytora.156ms,5748RPM/69954bajty,
coherent0/coherent_refusals2; exit0 oznacza ukończony pomiar odmowy.

To wskazuje konkretny błędny wymóg naszego czytnika: widoczny preset w tej
sesji nie należy do context2C0. Final2 częściowej odmowy nie jest pełnym
źródłem lub prawem aktywacji. Przygotowywana korekta dopuści wyłącznie
ten dokładny wariant przy shown1 i pełnej typed ścieżce. Obce modale nadal
odmawiają. Warunki surface, w szczególności context110, wymagają osobnego
pomiaru po przejściu całego źródła; nie zostaną zmienione na podstawie207.
Przegląd istniejącej Ghidry `game-rules-panel-flags-defaults-20261018.txt`
w TEMP i instrukcji `rules-panel-leaf-metadata-20261018.json` potwierdza,
że Show1E32750/Hide1E32760 są leaf8bytes/2instructions/no calls, zmieniają
tylko controller+E0. Wrappers1E356A0/1E356E0 prowadzą przez8069A0.
Nie dowodzi to późniejszej rejestracji widocznego widgetu ani jej braku.
Warunek własnego `preset==1` w context2C0 nie został potwierdzony istniejącym
pomiarem zamkniętego widoku lub tą Ghidrą; pozostaje hipotezą do sprawdzenia.
Brak aktualnego runtime kontraktu ontextedited, edycji, zapisu i powrotu
aktywnego presetu. Bez ponawiania otwarcia, nativecalls lub kampanii.

## Pełne źródło po korekcie — V43c, 19 października

Nowa alternatywa `mrw_modal_stamp` dopuszcza preset0/hidden1/count1 przy
dotychczasowej pełnej pętli tożsamości i shown1/typed layout/TNC. Capacity
jest nadal walidowaną pojemnością tablicy, nie znacznikiem modalności.
`mrw_surface` nie został zmieniony. [Artefakt1737](../build/reports/preset-nonmodal-source-artifact-1737CB3815C2-20261019.json)
przeszedł Core Werror, source501 i actor118, razem619/619; pozostałe źródła
skompilowanego baseline9550 niezmienione, hashes przed/po zgodne, review PASS.
1737 zawiera wcześniejszą diagnostykę witness/mapy i nie jest zainstalowany.

[V43c](../build/reports/rules-preset-active-metadata-33608-134368397705827362-7D02-20261019-v43c-20261019-001620-0868562.txt)
z aktualnym source workspace odczytał pełny MRW/sourcepair/final2 trzy razy
(4,4–4,9ms). Dwie próbki metadanych przeszły double/final2; pozostałe BUSY
i odmowy finalizacji nie są sukcesem. Sześć prób,313ms/43691RPM/477995bajtów.
To bounded helper, z foreground_proof0, nie uruchomienie nowej DLL lub akcji.
Przed/po potwierdzono dokładne7D02/start43/EXE/manifest4/pliki4/Core/archive.

Edytor: maximum240, composing0, validatorNULL, changed1 i edited1.
Changed ma VT65830C0/dispatchC54440, bez odczytu jego pól closure.
Edited ma dokładny VT656E148/dispatchE72A70, callee3163520, signed_delta0,
receiver==editor; nie==Rulescontroller/window/supplieddata. Payload+18..147
nie został odczytany. To zamyka pola adaptera, ale **nie** pełny backend
zmiany draftu. Ghidra i instrukcje już istnieją: `tooltip_engine_listener-leaves-20261008.txt`
oraz `tooltip_engine_event4-tail-20261008.txt` w TEMP.3163520 pobiera tekst
getterenVT260 i przekazuje własny StringAny oraz captured descriptor
do31421C0. Nie jest bezpośrednio setterem `(controller,string)`.

Close binding i enabled są zgodne, target_path/roots/tools poprawne,
wszystkie cztery liczniki0, oba focus0 i trzy capture0. Surface nadal
odmawia na pierwszym warunku2: context110 jest niezerowy i różny od obu
okien. Modal vector to nadal dokładny hidden1 bez presetu. Sama odmowa
surface nie unieważniła spójnego pomiaru metadanych; nie daje prawa CLOSE.
Istniejąca Ghidra31340B0 wskazuje, że110 jest hovercandidate, a focus118
i topwindow mają osobne drogi. Trwa sprawdzenie instrukcji i callerów;
nie zmieniono tego guardu ani nie wykonano przycisku. Kolejny krok to
poprawny kontrakt powierzchni klawiaturowej, potem dopiero edycja draftu.

## Klawiatura a hover110 — kontrakt powierzchni

Istniejące raporty zgodnego EXE rozstrzygają znaczenie110:
[picking](../build/reports/tool-dialog-ghidra-picking-20261001.txt),
[kontekst](../build/reports/tool-dialog-ghidra-context-20261001.txt),
[input refs](../build/reports/tool-dialog-context-input-refs-20261001.txt) oraz
niezależne [instrukcje](../build/reports/tool-dialog-context-methods-20261001.txt).
Setter31340B0 otrzymuje wynik
pickera według punktu/capture, emituje leave/enter dla starych/nowych
ścieżek i zapisuje context110 (instrukcja3134267). Focus118/pending120 ma
osobny3134940; top-root jest wybierany z list lub bazowegoD8.110 nie jest
uniwersalnym identyfikatorem aktywnego okna. Bieżący adres110 z V43c nie
został sklasyfikowany; nie jest używany jako prawo aktywacji.

Niezależna kontrola drogi MRW potwierdziła, że wspólny aktor nie wymaga
hover110. Powtarza świeży MRW/source/job/binding i `menu_action_state`,
następnie wylicza środek rzeczywistego rect i sprawdza NativePick w obcych
special roots, własnym special oraz root; wymagany wynik to dokładny
binding.button. Dalej obowiązują ButtonEventBlocked32921B0, ModeCE0110,
ponowna tożsamość/freshness i pełne event12/13 na HWND. Ghidra i instrukcje
tych bramek są już w raportach `tool-dialog-ghidra-activation-20261001.txt`
i `tool-dialog-ghidra-render-20261001.txt`; nie wykonywano nowych nativecalls.
Widget+110 jako alpha i slotVT110 jako handler to inne pola.

Wdrożona w kodzie korekta lokalnego `mrw_surface` usuwa zależność od aktualnego
hover, a w jej miejsce zachowuje pełne świeże rozpoznanie zawartości listy
obu dozwolonych postaci: preset1 z opcjonalnym dokładnym hidden albo
preset0/hidden1/count1. Samego matches1 nie można po prostu usunąć.
Header i każda tożsamość, typ, nazwa, flagi, rodzic, context oraz świeże
unikalne członkostwo hidden w layer muszą pozostać zgodne. Liczniki,
focus, capture, typed path/canvas, roots/tools i wszystkie natywne bramki
pozostają. To kontrakt klawiatury tej jednej rodziny; pozostali konsumenci
110 (AccountMessage/DlcWarning) nie są zmieniani. Nowy `mrw_modal_current`
sprawdza świeży header, ten sam zestaw wpisów co pin, każdy typ/rodzic/context/
nazwę/flagi, unikalne świeże layer membership oraz powtarza pola/header/entries.
Nie kopiuje pełnego NgLobbyProof i nie alokuje pamięci. Zmiana do innej
poprawnej postaci listy przy starym pinie również odmawia.

[Artefakt91C9](../build/reports/preset-keyboard-surface-artifact-91C925237B4D-20261019.json)
przeszedł Core Werror, actual-source/surface943 i actor118 =1061/1061.
Zmieniono tylko source i jego fixture względem1737; hashe przed/po zgodne,
niezależny review PASS. Testy obejmują trzy warianty listy, różny hover,
mutacje po zachowanym źródle i oba finały RDS. To fixtures, nie wykonanie
NativePick/Close w EU5 lub ocena NVDA.91C9 niezainstalowana; gra nadal7D02.
Następna próba ma sprawdzić otwarcie/potwierdzenie i jeden Escape do Zasad,
bez nazwy, zapisu lub kampanii.

Edycja pozostaje osobną luką: instrukcje3163080 pokazują `changed` po
rzeczywistej zmianie, potem `edited` tylko przy notify!=0; identyczny tekst
pomija obie listy. Setter323AFE0 zachowuje walidację i używa notify0.
3163520 przekazuje własny tekst oraz captured descriptor do31421C0.
Nie zmierzono celu changed ani kontrolnych funkcji deskryptora edited;
nie ma dowodu aktualizacji draftu/controller+C8. Nie podłączono edycji
na podstawie samego setter/getter lub adresu3163520. Istniejące dowody:
`rules-preset-edit-notify-instructions-20261019.txt`,
`tooltip_engine_actual-text-setter-bound-20261008.txt` oraz
`tooltip_engine_listener-leaf-20261008.txt` w TEMP. Bez nowych dekompilacji.

## 91C9 start45 — otwarcie i odmowa powrotu

Po guardzie zamkniętej gry/EXE1.0/C0DB/manifest4/pliki4 i zweryfikowanej kopii
do7D02 (`build/inprocess-backups/20261019-024253-977-preset-keyboard-81283fef/`)
zainstalowano tylko własny Core91C9. [Nowa jednorazowa zgoda/start45](../build/reports/preset-keyboard-surface-start-20261019-45.json)
potwierdziła PID45604/creation134368441771887268/Corebase140714561568768/
size8478720, bez wejścia/kampanii. [Skrypt wymiany i próba44](../build/reports/preset-keyboard-install-attempt44-20261019.md)
opisują wcześniejszą odmowę null backup przed startem oraz poprawkę
sprawdzoną na własnych plikach7/0; Core/testów C nie zmieniano ponownie.

Użytkownik zgłosił otwarcie dopiero za drugim razem — pierwsza próba dawała
trwającą aktualizację GUI. Jeden Escape następnie odmówił „Nie potwierdzono
możliwości wykonania akcji zestawów zasad”. [Ownlog po Escape](../build/reports/rules-activation-evidence-45604-134368441771887268-91C9-20261019-v45-20261019-005507-0073353.txt)
z pełną kontrolą sesji/instalacji przed i po nadal kończy się token8/id118/
dispatch7/62ms otwarcia. Nie ma nowego dispatch zamknięcia; samego otwarcia
nie utożsamiamy z ACK. Użytkownik pozostawił aktywne okno, bez ponowienia Escape.

[Sonda V45](../build/reports/rules-preset-active-metadata-45604-134368441771887268-91C9-20261019-v45-20261019-005209-7804072.txt)
ma minimalny scaffold bez PDB/DbgHelp i bez starego splitu110. Wymaga aktualnego
źródła, dwóch próbek metadanych, świeżej pary source i dwóch raw final passes;
foreground jest jawnym stubem/proof0, nie uprawnieniem do akcji. Po blokadzie
cache kompilatora w piaskownicy nowa zgoda pozwoliła na kompilację i jeden
bounded pomiar; pełne pre/post/session/EXE/manifest4/pliki4/Core/archive,
hashy źródeł/binary/reader PASS.8 prób,3 pełne źródła,2 metadane/final2,
422ms/56015RPM/615581bajtów. Kod/metadata/bin i raport zachowane osobno.

Pokazane okno: maximum240, composing0, validatorNULL, changed1/edited1,
Close binding/enabled1. Changed ma exact65830C0/C54440, callee32BEB70,
receiver różny od czterech porównywanych obiektów. To nie dowodzi foreign
odbiorcy. Istniejąca Ghidra `tooltip_engine_listener-leaves-20261008.txt`
i instrukcje `tooltip_engine_listener-target-leaf-20261008.txt` w TEMP
zamykają32BEB70 jako writeBYTE[receiver+284]=1;ret. Powiązanie rendereraD0
wymaga osobnego VT/backref, którego tu nie czytano. Edited pozostaje
656E148/E72A70→3163520/receiverEditor/delta0. Żadnych nazw/StringAny ani
payloadu edited+18..147 nie czytano; backend draftu nadal niezamknięty.

Actual bieżący `mrw_surface` zwrócił0 w obu spójnych próbkach, focus118/120
był pusty. Helper nie czyta foreground/job/serial; nie ma podstaw przypisać
odmowy stubowi. Pozostałych warunków nie rozdzielono: modal-current/layer,
counts/capture, disabled/alpha ścieżki i roots/tools. V45b przygotowuje
wyłącznie numeryczny split dokładnego bieżącego helpera z actual-agreement
i pełnym źródłem/final2. Nie zmieniać guardów na podstawie samego surface0.

## V45b — błędne utożsamienie dwóch warstw

[Odrębny V45b](../build/reports/rules-preset-active-metadata-45604-134368441771887268-91C9-20261019-v45b-20261019-010135-0903282-a9cfe26e9ddd4cc2bd8fe72f67432f7f.txt)
z pełnym session/EXE/version/manifest4/all4/Core/archive i source/binary
provenance przed i po:6 prób,2 pełne źródła i2 spójne odmowy metadanych/
final2,312ms/37884RPM/420576bajtów. Bieżący actual helper i diagnostyczny
split zgodnie dały0, w tym actualModal==splitModal; pierwsza odmowa4
to `l->view.layer!=pin->layer`. Context/root zgodne, oba adresy warstw
niezerowe i różne. Wymóg dodany w91C9 nie wynika z modelu obu ścieżek.

Rules view wyprowadza swoją warstwę ze świeżej typed path okna do root,
a lobby proof ze świeżej ścieżki lobbyview. Pełny MRW/sourcepair/final2
przeszedł dla tych odrębnych warstw przy wspólnym root/context. Nie wolno
utożsamiać ich tylko dlatego, że używają tego samego pola `layer` we własnych
strukturach. To diagnoza własnego warunku, bez nowego ABI lub wywołania.
Odczyty późniejsze niż pierwsza odmowa mają mask0 — nie są dowodem poprawnych
modal entries/counts/capture/targetpath/roots. Sam stage4 nie dowodzi jeszcze
pełnej gotowości surface po korekcie.

W przygotowaniu korekta tylko tej równości, z zachowaniem oddzielnego pełnego
MRW path/root/context, świeżego hidden-layer membership i natywnego
NativePick/Mode/blocked. Fixture ma zbudować prawdziwe dwa osobne poddrzewa
pod wspólnym root. Odrębny V45c sprawdzi aktualny poprawiony helper w tej
samej otwartej grze przed instalacją; installed Core pozostaje91C9.
Brak ponowienia Escape, edycji, zapisu i kampanii. V45/V45b exe/metadata/
raporty pozostają zachowane; nie uruchamiać ich po zmianie źródła.

## V45c i gotowa917B — pozostałe warunki przechodzą

[Artefakt917B](../build/reports/preset-separate-layers-artifact-917BECEFD01E-20261019.md)
usuwa tylko równość obu warstw. Fixture buduje realne oddzielne poddrzewa,
odświeża anchor i MgrView prawdziwymi readerami;1038 source/surface i118
actor PASS, Core Werror, before/after identyczne, baseline91C9 poza dwoma
dozwolonymi plikami C/inc bez zmian. Niezależne review PASS.

[V45c](../build/reports/rules-preset-active-metadata-45604-134368441771887268-91C9-20261019-v45c-20261019-011231-4234858-b9239b7331174ce99997cc4ba5dfbb9f.txt)
z exact session/EXE/version/manifest4/all4/Core/archive i provenance przed/po
uzyskał2 pełne źródła i1 spójną parę metadanych/final2 w8 próbach;
375ms/55836RPM/612418bajtów. Miękki target2 nie został osiągnięty;
nie powtarzano pełnego udanego pomiaru. Actual corrected helper i split
zgodnie surface1/modal1, mimo layer_equal0. Kolejne pola rzeczywiście
odczytane: hidden1/count1, masks511/4095, layer63, counts/focus/capture0,
target_path1 i wszystkie roots/tools1. Foreground/activation proof0.
To helper poprawionego workspace, a nie loaded917B lub Close/NativePick/NVDA.

917B niezainstalowana; w grze nadal91C9/start45. Użytkownik odzyskał powrót
do Zasad przez Ctrl+Shift+F12 → Escape raz → Ctrl+Shift+F12 → Tab. Tej próby
awaryjnej nie powtarzać ani nie przedstawiać jako naprawionego Escape.
Przed wspólną wymianą pozostaje diagnostyczna próba dziecka tooltipu.

## Pomiar zamkniętego okna

Odczyt V2 w PID38748, creation134367496735580201, na zainstalowanej D0C4:
[raport](../build/reports/rules-preset-metadata-38748-134367496735580201-20261018-v2.txt).
Pełne dwa końcowe sprawdzenia zależności potwierdziły 22 węzły, jeden edytor,
`shown=0`, zgodny MapDocument i MgrView. Nie czytano żadnych TEXT ani buforów
edytora. To pomiar ukrytego presetu przy otwartych Zasadach.

Okno `game_rules_preset`, VT6565C10, jest w body[2].child1. Edytor
`preset_name_edit`, VT656DE80, leży w window.child0.child1.child0.
Getter VT260=3163500 i setter VT248=323AFE0 odpowiadają rozpoznanej klasie
edytora DLC. Nie dowodzi to zgodności callbacku zmiany nazwy presetu.

Stopka ma trzy rzeczywiste przyciski. Usuwanie według nazwy ma primary
1E34E00 z nested1E34F60. Zapis i nadpisanie mają każdy pełną sekwencję
1E34D80 →787610 →1E356E0. Zamknięcie ma osobny action1E356E0. Otwieranie
z panelu Zasad ma pełny action ShowPresetWindow →SetPresetSaveName,
rozpoznany w osobnym binderze panelu. Samo dispatch/Hide nie jest ACK zapisu.

Dwa callbacki przewijania VT657A848/dispatch963160 mają inną klasę niż
znane skrypty. V2 publikuje tylko ich numeryczne VT/dispatch, bez zakładania
offsetów owner/expression. To usunęło błędną odmowę V1 na jedenastym węźle;
nie stanowi nowej obsługi przewijania.

## Backend overwrite/delete

Niezależny zakres V2 potwierdził controller+120 →VT62924B0 i controller+160
→VT628BFD8; oba sloty VT10 wskazują858930. Celowana Ghidra w istniejącym TEMP
(`lobby-confirm-preset-flat-20261018.txt`, complete=true) oraz niezależny odczyt
instrukcji rozróżniają ten wariant od Observera:

- 858930 przenosi argument R8 do argumentu RDX dla748AE0;
- 748AE0 kopiuje/przenosi przekazaną kontynuację stdfunction, której wewnętrzny
  wskaźnik znajduje się w +38 **argumentu kontynuacji**;
- kopia jest wykonana przez VT10, następnie zwolniona przez VT20;
- ten helper nie buduje ToolDialog/MsgBox i nie czyta backendObject+38.

Nie należy odczytywać backendObject+38 jako domniemanego inner callbacku.
Wniosek o braku buildera dotyczy tej konkretnej zmierzonej pary backendów,
nie wszystkich możliwych wariantów. Native Save/Delete nadal wymagają pełnych
skutków kontynuacji, świeżego modelu i osobnego ACK.

SaveNow1E33BF0 zbiera bieżące ustawienia oraz Ironman i aktualizuje właściwy
backend presetów, następnie listę controller+80, selected+C0 i shown+E0.
Ghidra wskazuje backend838D418 →virtual10 oraz jego vector+40/count4C;
pozycja presetu ma ustawienia w +18/count24 i Ironman+30. Typ backendu i
żywy wynik po zapisie pozostają do potwierdzenia. Nie ogłaszamy trwałego zapisu
na podstawie samych pól widoku.

## Edycja nazwy

Ghidra rejestracji (`lobby-sort-preset-edit-20261018.txt`) ustala
OnPresetSaveNameEdit→wrapper1E351A0 i OnPresetSaveNameChange→wrapper1E35320.
`rules-preset-editor-callback-20261018.txt` oraz instrukcje rozdzielają ścieżki:

- 323AFE0 zachowuje walidację edytora, lecz wywołuje VT280=3163080 z notify0;
- 3163080 obsługuje callbacki changed przy widget+2D0, natomiast callbacki
  edited przy +420 wykonuje tylko w gałęzi notify różnej od zera;
- GUI presetu deklaruje **ontextedited**. Sam setter użyty przez DLC nie jest
  zatem dowodem aktualizacji draftu presetu;
- model1E338F0 przyjmuje controller i CUTF8String, nie widget. Kopiuje nazwę
  do controller+C8. 1E33910 ma odrębną ścieżkę kopiowania nazwy.

Potrzebny jest numeryczny pomiar faktycznego edit+420/+2D0, ewentualnego
walidatora+408 i pełnego ABI ścieżki edycji. V3 przygotowano do odczytu
**zamkniętych** Zasad i zachowanej znanej ścieżki, bez otwierania okna i bez
wartości prywatnych. Nie daje powierzchni ani zgody na aktywację.
[Wynik V3](../build/reports/rules-preset-editor-metadata-38748-134367496735580201-20261018-v3.txt)
potwierdził stan zamkniętych Zasad, ale odmówił na ścieżce przed callbackami;
ostatnia próba była BUSY. Nie potwierdził420 ani walidatora. V4 dodaje tylko
numeryczne wskazanie odmówionej krawędzi i surowe nagłówki, z tymi samymi
bramkami. Nie wolno traktować takiej diagnostyki odmowy jako source proof.

V5 rozstrzygnęło tę odmowę na drugiej krawędzi: przekazany parent miał
`flags=24028`, a rzeczywisty, stabilny parent miał `flags=22624028`.
VT630FE00, count/capacity2, pojedyncze członkostwo oraz parent/context dziecka
były zgodne. MRC obcina flagi do publicznej szerokości, natomiast dokładne
`mgr_membership` ponownie czyta pełne flagi. Nowy lokalny reader MRW zachowuje
pełne `MgrNode` dla root/child/końcowych próbek; wspólne MRC i MGR pozostają
bez zmian. V6 przygotowano z tą samą lokalną reprezentacją do dalszego
numerycznego pomiaru420/walidatora, nadal bez prywatnych wartości i bez akcji.

[Wynik V6](../build/reports/rules-preset-editor-metadata-38748-134367496735580201-20261018-v6.txt)
z 18 października potwierdził tę ścieżkę w pierwszej próbie, z dwoma końcowymi
sprawdzeniami zależności. Zasady były zamknięte (`rules_state=1`), okno
zestawów ukryte (`shown=0`). Zmierzono `maximum=240` i pusty wskaźnik
walidatora+408. Wynik dotyczy tego konkretnego stanu; nie dowodzi, że walidator
nigdy nie występuje.

| Lista edytora | Liczba | VT callbacku | Dispatch |
| --- | ---: | --- | --- |
| changed +2D0 | 1 | 65830C0 | C54440 |
| edited +420 | 1 | 656E148 | E72A70 |

Obie klasy były poza rozpoznanymi kształtami tej sondy (`known=0`): nie czytano
owner/expression ani prywatnego payloadu. Wartość `owner_same=0` nie oznacza
zmierzonego obcego właściciela — tego pola dla nierozpoznanej klasy nie
odczytano. Nie czytano TEXT ani buforów, nie wywołano funkcji gry i nie
zapisano pamięci procesu. `source_final2=1` potwierdza ten odczyt metadanych;
`surface_permission=0` pozostaje celowo niezmienione.

VT65830C0/C54440 występuje już w osobnym kontrakcie listenera tekstu tooltipów
(`tte_listener_allowed` oraz `tnr_captured_stamp`). Tam dopuszczenie wymaga
konkretnego callee, odbiorcy i relacji z rendererem własnego prefabu. V6 nie
mierzyło tych pól edytora presetu, więc samej zgodności VT nie można przenieść
na prawo wywołania ani na wspólny layout callbacku edited.

Lista braków z 18 października; nowszy audyt poniżej zawęża E72A70:

- E72A70: cel zmierzonego edited callbacku; statyczna tabela `.pdata` nie ma
  obejmującego wpisu, zatem granice i ABI trzeba ustalić w celowanej analizie
  instrukcji przed dekompilacją. Nie zakładać owner/expression znanej klasy
  skryptowej.
- C54440: również bez wpisu `.pdata`; istniejący raport PE/Capstone
  `tooltip_engine_listener-leaf-20261008.txt` obejmuje ten mały adapter, lecz
  nie potwierdza rzeczywistego callee/odbiorcy w obecnym edytorze presetu.
- 3161D60:106 i 3237CE0:65: dokładne początki i długości z `.pdata`, jako
  kandydaci do wyjaśnienia natywnej drogi edycji/notify. Ich semantyka w tej
  ścieżce pozostaje niepotwierdzona; nie są gotowym API do wywołania.

W tym etapie nie uruchamiano nowej Ghidry ani dodatkowych testów na potrzeby
powyższego uzupełnienia dokumentacji.

### Audyt blokad edycji — 19 października

Użytkownik zlecił sprawdzenie blokad przed wymianą DLL. Świeży hash i wersja
zainstalowanego EXE: C0DB/1.0, ścieżka jak w warunkach projektu. Odczyt kodu
potwierdził, że edycja nie jest jeszcze podłączona: `map_rules_preset_editor.inc`
nie ma include ani wywołań swoich `mrw_private_dialog`/`mrw_private_values_sample`.
Ten moduł zbiera wybór lub tekst, ale nie zatwierdza go w grze. Kontroler
okna daje Enterowi i Escape wyłącznie powrót; aktor dopuszcza tylko OPEN/CLOSE,
z jawną odmową SAVE/OVERWRITE/DELETE_NAME. Nie wystarczy usunąć tej odmowy.

Pozostałe brakujące kontrakty:

- **Nazwa:** setter323AFE0 korzysta z notify0, podczas gdy preset ma
  ontextedited. Potrzebna jest pełna droga z walidacją do modeluC8 i prywatny
  odczyt porównawczy po zmianie. Bezpośredni model1E338F0 nie jest zamiennikiem
  kontraktu edytora.
- **Wybór:** widoczny dropdown i lista prywatna mają tylko helper odczytu.
  Brakuje natywnego bindingu indeksu, pełnego onselectionchanged1E353A0/Apply
  oraz ACK wszystkich reguł, Ironmana i właściwego zestawu.
- **Zapis i usuwanie:** bindery stopki istnieją, ale nie ma podłączonego
  żądania i właściwego potwierdzenia skutku. Obecny `mrw_ack_sample` wymaga
  niezmienionych ustawień, Ironmana, selected i katalogu; to ACK open/close.
  Nie można użyć go do mutacji katalogu. Zapis wymaga dowodu właściwego
  obiektu/nazwy i pełnej zawartości, usunięcie zachowania pozostałych wpisów.
  Dispatch, zanik okna lub odświeżenie controller+80 nie dowodzi trwałego zapisu.
- **Aktywny widok:** dotychczasowy pomiar dotyczy ukrytego okna. Po otwarciu
  trzeba potwierdzić jego rzeczywiste ścieżki, modalność i warunki edytora.
  Ponadto helper dropdownu miesza maskowane `mrc_child` z pełnym
  `mgr_membership`; wymaga ujednolicenia reprezentacji lub odrębnego dowodu
  na tej ścieżce. Nie ogłaszamy tego przyczyną bieżącej odmowy otwarcia.

Celowana Ghidra12.1.4 w istniejącym TEMP, bez autoanalizy lub kopii gry:
`rules-preset-edit-notify-20261019.txt` (dwie funkcje, complete=true) oraz
`rules-preset-edited-adapter-20261019.txt` (complete=true). Ciał nie kopiowano
do projektu. Niezależny odczyt PE/Capstone:
`rules-preset-edit-notify-instructions-20261019.txt` i
`rules-preset-edited-leaf-window-20261019.txt`, również tylko TEMP.

Instrukcje zamykają osiągalny leaf E72A70–E72A86 (span16hex, brak wpisu
.pdata). Okno odczytu40hex nie jest rozmiarem funkcji; obejmuje też padding
i początek kolejnej. Adapter bierze callee z callback+8, signed korektę
odbiorcy z+10, bazę z+148 oraz ustawia RDX na własny payload+18. To nie
zwykły callback `(controller,string)`. Ghidra ostrzega o indirect jump i
pomija RDX w odzyskanym prototypie; obowiązuje tu niezależna obserwacja
instrukcji, nie sam tekst dekompilatora. V6 potwierdziło klasę/dispatch,
lecz nie mierzyło rzeczywistego callee, korekty, bazy lub payloadu. Ich
związek z controller i edited-listą nadal wymaga numerycznego proof.

3161D60:106 kopiuje wynik gettera lub bufor+3C8 zależnie od composition54B,
przekazuje go i zachowany drugi argument do31421C0, następnie zwalnia kopię.
3237CE0:65 prowadzi przez sprawdzenie typu do32C1170. Ghidra i instrukcje
potwierdzają te przepływy, ale nie dowodzą kompletnej operacji zapisu nazwy.
Nie podłączono eksperymentalnego setter/notify ani bezpośredniego modelu.

Najmniejszy kolejny etap edycji: po potwierdzeniu aktywnego okna ustalić
rzeczywiste pola adaptera i pełną ścieżkę edycji, następnie podłączyć samą
zmianę draftu z porównaniem edytor/model. Zapis i wybór zestawu wymagają
osobnych ACK. Audyt nie dodał nowej funkcji edycji do próby i nie zmienił gry.

## Przygotowany kod i ograniczenia

### Odmowa ukrytej stopki — 19 października

Próba użytkownika na E136/start41 End→Góra→Enter odmówiła otwarcia.
[Świeży log aktywacji](../build/reports/social-profile-activation-38388-20261018-221252.txt)
nie ma nowego tokenu po26. Sam brak tokenu nie wyznacza konkretnej bramki.

[Odczyt V41b](../build/reports/rules-preset-read-38388-134368328510748134-E136-20261019-v41b-20261018-222608-8509331.txt)
potwierdził przed/po sesję38388/creation134368328510748134, EXE C0DB,
manifest/pliki4 i loadedE136. Sonda korzysta z oryginalnego MRW source pod
lokalnymi nazwami, po jawnym diagnostycznym stubie foreground. Lokalny
MgrJob pochodzi z aktualnego mp_snapshot/mgr_view/selection; nie jest
stanem ani historią kontrolera zainstalowanej DLL. Nie czytano prywatnych
nazw, tekstu edytora lub PDB, nie wywołano gry i nie wysłano klawiszy.

Pięć spójnych obserwacji niezmienionego diagnostycznego odczytu zakończyło
się na warunku105/node12: Delete stopki, rawflags8, shown0. Oryginalny
source odmawiał po253 odczytach; osobny split ma pełne final2 dla samych
obserwacji odmowy. Historyczny V2 powyżej już zmierzył root24018 i wszystkie
trzy stopki z rawflags8. Wymóg wyłącznie masek0/18 w tych metadanych był
zbyt wąski dla potomka ukrytego rodzica.

Diagnostyczny wariant dopuszczał maskę8 tylko przy shown0 i typed preset
window z maską18. Trzy próbki przeszły pełne dwa źródła/layouty/canvas i
final2, około3,9–4,8ms. Jedna wykazała spójny BUSY, kolejna została odrzucona
przez finalizację; odrzuconych wyników nie zaliczamy do poprawnych odczytów.
To kopia diagnostycznej sekwencji, nie wykonanie akcji lub dowód limitu HWND.

Nie zmieniamy aktywnych stopek, binderów, surface, fokusu ani callbacków.
Maska10 nadal odmawia. TNC weryfikuje effective hidden po bicie8 oraz pełny
canvas/transition; podwójny layout i final2 zachowują wszystkie surowe flagi.
Pochodzenie semantyki: istniejące Ghidra30DCEA0/3102E50 w TEMP oraz własny
[kontrakt Show/Hide](../build/reports/tooltip_engine_native-open-contract-20261008.md#rzeczywisty-showhide-wcześniejsza-analiza-granic)
i [kontrakt canvas](../build/reports/tooltip-canvas-state-contract-20261008.md).
Nie wykonywano nowej dekompilacji ani nie zmieniano tych mechanizmów.
Rozpoznanie ukrytej stopki nie daje jej prawa aktywacji: binder i surface
wymagają osobno shown i widocznego przycisku. Aktywny modal nadal nie został
zmierzony ani otwarty w NVDA. Kod i sprawdzenia wspólnej korekty w STATUS.

Pierwszy [V41](../build/reports/rules-preset-read-38388-134368328510748134-E136-20261019-v41-20261018-222124-2567664.txt)
ma użyteczny split odmowy, lecz jego pole ACTUAL odmówiło przed pierwszym
RPM z powodu fizycznego foreground scaffolda. Nie traktować tego jako
wyniku źródła. V41b naprawia wyłącznie metodę diagnostyczną; oba raporty
i zestawy źródeł pozostawiono oddzielnie. Hipoteza fokusu po Ironmanie nie
została potwierdzona; w spójnych bieżących próbkach oba pola były zerowe.

Nowe `map_rules_preset_content/binding/source/activation.inc` rozdzielają
metadata, pełne wiązania, źródło i aktora. Actor dopuszcza wyłącznie pełne
open2/close1. ACK wymaga świeżego okna i niezmienionych zasad, Ironman,
zestawu, zakładki i kraju. Aktywny wariant źródła jest prywatny dla MrwSource;
zwykły ng_lobby_ready/mp_snapshot i ich wyjątek ukrytego przygotowania pozostają
bez zmian. Nie wolno przekazywać tego wariantu do zwykłego mp_surface_ready.

Fizyczna ścieżka aktywnego presetu i jego odwrotna próba nie są jeszcze
zmierzone. Jeśli Show zmieni rodzica albo modal ma inną postać, reader odmówi.
Nie rozszerzamy dopuszczenia na dowolny modal lub podkład.

Zakres przygotowanego wspólnego artefaktu kończy się na minimalnym otwarciu
i powrocie z okna zestawów. Aktywna powierzchnia oraz komunikaty NVDA muszą
najpierw przejść próbę użytkownika. Wybór zestawu, edycja nazwy, zapis,
nadpisanie i usuwanie pozostają nieprzygotowane do użycia; obecność ich
metadanych, binderów albo prywatnego dialogu nie zmienia tego ograniczenia.

`map_rules_preset_editor.inc` zawiera prywatny standardowy edytor i listę,
limit240, Escape/anulowanie i drugi Enter15s dla zastosowania zestawu.
Ten moduł zbiera wybór; nie jest jeszcze podłączony do mutacji. Odczyt nazw
ma pozostać wyłącznie w prywatnym edytorze/mowie, z pełnym source proof przed
i po nim. Wartości nie wchodzą do ActivationRequest.

Wybór presetu ma osobny brakujący kontrakt: rzeczywisty dropdown VT656ECF8
i jego onselectionchanged1E353A0 →787610. Sam indeksC0/lista+80, podpis ani
ukryty wiersz nie wystarczają do wywołania. Nie zastosowano takiego obejścia.

Rodzaj sprawdzenia należy zachować przy dalszym raporcie: V2 to pomiar runtime
bez wywołań, Ghidra/instrukcje to statyka, fixtures to substytuty własnych usług,
a ocena aktywnego okna i NVDA nadal wymaga odrębnej próby użytkownika.

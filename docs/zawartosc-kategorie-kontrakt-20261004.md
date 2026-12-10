# Zawartość: kategorie i publiczne wpisy — kontrakt, 4 października 2026

Zakres obejmuje rzeczywiste rozwijanie/zwijanie kategorii zakładki Zawartość
oraz podstawowe, widoczne nazwy i odnośniki jej kart. Tooltipy, rozpoczęcie
kampanii i aktywacja odnośników pozostają poza zakresem. Dokument obejmuje
badanie i pierwszą implementację zainstalowaną w Core7E3E. Użytkownik zgłosił
odmowę żądania rozwinięcia. Dalsza [diagnoza i poprawka transportu oraz mowy](odmowy-licznikow-i-kategorii-20261004.md)
mają osobny raport; aktualny stan instalacji i próby jest w najwyższym STATUS.

## Źródła i wersja

Przed badaniem ponownie sprawdzono zainstalowany
`C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe`:
SHA256 `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.
Nie kopiowano plików gry. Odczytano najwyższy STATUS i istniejące kontrakty
Vars, panelu i mapy; stan instalacji/próby prowadzi root w STATUS.

Nowy `build/reports/content-categories-api-20261004.json` pochodzi z
przejrzanego `survey_gui_api.py`. Własne raporty `content-category-*-bounds-20261004.txt`
zawierają niezależne PE/Capstone, z weryfikacją tego samego hash. Root uruchomił
przejrzany `Invoke-EU5TargetGhidra.ps1` po terminalowej zgodzie: istniejący
projekt TEMP, Ghidra12.1.4, pięć celowanych funkcji, wszystkie complete=true,
transakcja cofnięta, bez pełnej autoanalizy.
Wynik: `build/reports/content-categories-native-ghidra-20261004.txt`.
TEMP był uzgodniony z drugim agentem, bez równoległych instancji Ghidry.

## Definicja GUI

Zgodny `game/in_game/gui/multiplayer_lobby.gui:2870–2971` wybiera
`GameLobby.GetUniqueContentCategoriesSortSearch`, a we właściwym bloku
datamodelu używa `GameLobby.GetUniqueContentCategories`. Widoczny
`laws_list_item` ma niepusty `UniqueContentCategory.GetUniqueContentItems`.
Jego nagłówek pokazuje `GetName` i liczbę wpisów. Pełna zadeklarowana akcja
`law_type_button` to:

`GameLobby.Vars.SetOrToggle('category', UniqueContentCategory.GetName)`.

Obie strzałki nagłówka i lista potomków są warunkowane odpowiednio przez
`HasValue('category', GetName)` lub jego negację. To stan gry, nie własne
rozszerzenie drzewa. Góra/Dół, Home/End, Tab i samo ładowanie dokumentu
nie rozwijają kategorii. Enter przełącza jej stan; Prawa świadomie rozwija
zwiniętą kategorię. Lewa na potomku wraca do nagłówka bez akcji gry, a Lewa
na rozwiniętym nagłówku go zwija. Dzieci nie mają własnych aktywacji.

`laws_list_item` pochodzi z `government_lateralview.gui:1387`; rzeczywisty
przycisk to `card_header_button_01`, podczas gdy podpisy są osobnymi TEXT
w sąsiednim hbox. Podpis lub cały wiersz nie jest dowodem właściwego targetu
pickera. O liczbie i kolejności wszystkich faktycznych callbacków rozstrzyga
poniższy odczyt żywego compiled eventu, także po uwzględnieniu szablonów.
Zgodny `main_menu_buttons.gui:1492` definiuje `card_header_button_01` jako
button ze stylem/teksturą, bez dopiętej akcji; zakomentowany clicksound nie
jest częścią zdarzenia. Nie zastępuje to odczytu całej listy callbacków.

Widoczny `unique_content_item` ma własną nazwę TEXT z `GetName` i drugi TEXT
z `GetLink|e` (`multiplayer_lobby.gui:970/976`). Nie oznacza to aktywnego
przycisku odnośnika. Ikony DLC, epoki i praw oraz ich tooltipy pozostają
poza podstawowym odczytem. Czytać tylko faktycznie widoczne potomki.

## Typy i kontenery

| Element | Pochodzenie i dokładny adres RVA |
| --- | --- |
| UniqueContentCategory | rejestracja15983C0, runtime typeglobal83B8858 |
| UniqueContentItem | rejestracja15974C0, runtime typeglobal83B4F9C |
| Kategorie GameLobby | rejestracja118B90 → preparedE303B0:D3; kontener actualGameLobby+590, descriptor624A2C0 |
| Wpisy kategorii | rejestracja1D1BC0 → prepared1580700:D0; kontener Category+20, descriptor6246EC8 |
| Nazwa kategorii | rejestracja1D1A40 → prepared1580500:112 → native1573E60:3CC |
| Nazwa wpisu | rejestracja1CED80 → prepared157D610:1E → native1572AC0:1E |
| Odnośnik wpisu | rejestracja1CEE40 → prepared157D630:1E → native1572D20:FB |

Globali typów nie zastępuje nazwa RTTI ani historyczny numer runtime.
`UniqueContentTypeCategory` z Podsumowania jest odrębnym typem.

Ghidra potwierdza adresy kontenerów, a instrukcje getterów zakresu
E74690:93/A79CB0:93 potwierdzają arrayPTR+0, countINT32+C i elementy
pointer o kroku8. Powiązanie descriptorów z tymi getterami jest w raportach
`content-category-datamodel-descriptors-20261004.txt` oraz
`content-category-vector-vtables-20261004.txt` i `*-vector-methods-bounds-*`.
Nie są to vtable samych obiektów Category/Item. Capacity, metadane żywego
provided recordu, typowanie i całe członkostwo są poniżej powiązane w
odrębnych ograniczonych odczytach; nie obcinać listy do wizualnych wierszy.

Category+10 jest **wskaźnikiem do pełnej referencji kraju DWORD**, nie Country*.
Instrukcje1573E89/745470:B6 potwierdzają odczyt referencji przez ten wskaźnik,
indeksowanie DB według low24 i porównanie pełnego Country+10. Nie porównywać
QWORD Category+10 z adresem wybranego kraju. Wymagać świeżej pełnej referencji,
DB/source/member/provider oraz tego samego wybranego kraju z panelu.
Category+18 jest DWORD discriminator używanym przez GetName. Wnioski te
nie ustalały własnej vtable ani formy żywego supplied recordu kategorii.

Root wykonał odrębny ograniczony odczyt w PID38524:
`build/reports/country-categories-overview-typed-38524-20261004.txt`.
Przy widocznym Podsumowaniu actualGameLobby+590 miał siedem obiektów,
capacity9, wszystkie primaryVT639D8E8. To potwierdza żywe źródło kategorii,
lecz nie wiąże jeszcze widocznego przycisku Zawartości z supplied recordem.
Źródło +90 w tej samej próbie zawierało dwa obiekty VT637F658; nie jest
zamiennikiem +590 ani dowodem typu UniqueContentCategory.
Następny ograniczony rootowy odczyt
`country-categories-items-locale-38524-20261004.txt` potwierdził w tym samym
źródle Category+10 → pełny refCB oraz Itemy Category+20 o primaryVT639CB00.
Pierwsza kategoria miała 66 wpisów, a kategoria4 zero. Puste źródło jednej
kategorii jest zgodne z zasobowym ukrywaniem `Not(IsDataModelEmpty(...))`;
nie utożsamiać go z błędem lub pustą całą zakładką. Odczyt wykonano przy
Podsumowaniu, więc nadal nie dowodzi supplied recordu przycisku Zawartości.

## Nazwa, Vars i pełne zdarzenie

GetName kategorii zależy od aktualnego kraju i discriminatora: deleguje m.in.
gettery kultury/religii/innych danych lub lokalizację. Nie używać historycznej
nazwy, klucza lokalizacji ani własnej mapy rodzaju jako argumentu Toggle.
Puste/niepotwierdzone dane nie uprawniają do aktywacji.

Native1573E60 oraz Item1572AC0/1572D20 mają jawny wynik PdxString16 przekazany
w RDX i zwracany w RAX; rezultat może być owned. Instrukcje prepared1580500
dowodzą cleanup ujemnego tag15 przez5B09350. Ten kontrakt nie upoważnia do
wywołań na workerze. Podstawowe nazwy/linki mogą pochodzić ze świeżych
publicznych TEXT, z właściwym parserem stylu i bez tooltipów.

Vars ma wcześniejszy potwierdzony kontrakt Ghidry i instrukcji:
prepared1848560 → adapterEBE8E0 →1810E40; native ABI przekazuje
`(Vars*, firstPdxString*, secondPdxString*)`. Prepared getterE301E0 zwraca
actual GameLobby+500. `HasValue`18484C0/1810D10/EA76E0 wyszukuje pierwszy
argument i porównuje drugi. Vars.generation jest na GameLobby+508;
słownik+510 ma bucket40, key+8/value+18. Getter nie jest LobbyView+500.
Szczegóły i granice: `lista-i-drzewo-krajow-20261003.md` i raporty
`map-vars-{predicate,lookup}-ghidra-20261003.txt`.

Nowa kategoria ma dynamiczny drugi operand; dawny LIST binder z dwoma
literalami `tab/country_list` nie jest jej bindingiem. Potrzebny jest exact
literal48 `category`, dynamiczny GetName wraz z kompletnym grafem
nested96/args32/dependencies oraz freshly supplied Category i GameLobby.
Nie oceniać expressions podczas rozpoznawania; nie czytać nieaktywnych
pól union ani arbitralnych stringów. W pełnym zdarzeniu zachować regularne
listy, A08, manager, owner każdego callbacku, C0/C8, before/pending i aktywny
BYTE D0 (D1–D3 są niepotwierdzonym paddingiem).

Rootowy `country-categories-content-event-metadata-38524-20261004.txt`
potwierdził widoczną stronę3, initialized1 i redirect0 oraz cały zdarzeniowy
graf siedmiu nagłówków. Supplied Category ma type827 z global83B8858,
tag3, descriptor75EFA98, inline q8=Category639D8E8 i getter15823D0.
Unsupplied tag0 ma q0=0; q8..q28 bywa nieaktywnym tekstem/dopełnieniem i
nie jest czytane przez binder. Actual header BUTTON ma flags6000 i childcount1;
nie jest nim sąsiedni ROW z podpisem i licznikiem.

Wszystkie sześć regularnych grup jest puste, A08 ma jedną akcję z jednym
generic callbackiem VT630B4B0/virtual10=E75C20 i ownerem równym BUTTON.
Manager62FA988 ma single631D9B8/descriptor0 i właściwego ownera;
confirm/before/pending oraz C0/C8 są NULL, codes0,0,0 i tag0, contextcount0.
Expression1848560 jest kind3/type375, depIndex1, passed0/flag0;
dependencies dokładnie [827,375]. Args32 ma type0/kind1/wrapperE301E0.
Nested96 jest pojedynczy: kind2/type827/wrapper1580500, flag1,
argIndex1/depIndex0, bez własnych argumentów. Jedyny literal48 ma
descriptor75C46C8, argument0 i dokładne lowercase `category`.
Binder nie pomija dodatkowych akcji i nie ocenia tego grafu.

## Stan rozwinięcia i publiczne dzieci

`country-categories-after-user-click-38524-20261004.txt` zawiera odrębny
forward po ręcznym rozwinięciu Romańskiej. Nagłówek jest Category row
`2/0/0/2/0/0/0/2`, jego ROW0/1 ma sześć dzieci. Expanded ICON4 zmienił się
4038→4020, collapsed ICON5 4020→4038, a list VBOX1 z4038/count0 na
4020/count21. Każdy z tych obiektów ma właściwy kontekst/parent i alpha1.
Nie jest to jeszcze ocena aktywacji dostępności ani próba odwrotna jej ACK.

`mcc_expansion_state` wymaga świeżego MapDocument po Toggle, dwóch zgodnych
bindingów i dokładnie tych par flags oraz listcount==CategoryItems.count.
Sprawdza wzajemne podłączenie i unikalność potomków. Dodatkowym świadkiem
jest bounded Robin Hood lookup tylko klucza `category` w actualGameLobby.
Hash dwóch bloków `cate/gory` pochodzi z37DC150/37DC290 i niezależnych
instrukcji `map-vars-hash-tail-instructions-20261003.txt`. Nie czyta innych
wartości Vars. Porównuje **raw publiczny GetName TEXT**, a nie oczyszczony
podpis: znaczniki w wyniku GetName mogą być częścią wartości Vars.
Samą zmianę Vars.generation odrzuca jako dowód sukcesu.

Rootowy `country-categories-expanded-public-38524-20261004.txt` potwierdził
573 węzły,59 wpisów i21 potomków Romańskiej; wymagane znaczniki ich nazw
rozszerza osobno publiczny parser panelu. `country-categories-item-bindings-
38524-20261004.txt` powiązał rzeczywisty entry UBER4020/count2 pod list1/i
z supplied Item type801 z global83B4F9C, tag3, descriptor75EF9E0,
getter1582590 oraz q8=actualItem639CB00. Jest to inny descriptor/getter
niż Category. Name jest entry/1/1/0, a publiczny typ entry/1/1/1.
`mcc_child_binding_sample` wiąże tę parę z tym samym list/category ownerem,
pełnym członkostwem Category+20 i dwoma zgodnymi stemplami. Nie zakłada
tożsamości kolejności modelu i wizualnej listy, nie czyta Item payloadu,
tooltipu ani linku w modelu i nie dodaje aktywacji dzieci.

Publiczny kontrakt API: `mcc_button_binding_sample(doc,source,panel,index,out)`,
`mcc_binding_current(doc,source,cached,out)`, `mcc_binding_matches(before,after)`,
`mcc_expansion_state(doc,source,binding,expanded)` i
`mcc_child_binding_sample(doc,source,panel,index,category,out)`.
Cel native jest `binding.event.button`. Strict matches wymagane przed
dispatch; po nim ACK używa świeżego dokumentu ze zmienionym Vars generation
oraz zachowanej tożsamości Category/wybranego kraju/source.

## Integracja i potwierdzenie wyniku

1. Nowy niezależny binder kategorii wiąże bieżącą parę nazwa/licznik z
   rzeczywistym header button, tym samym country panel/zakładką Zawartość,
   typed Category oraz pełnym członkostwem kontenerów. Dwie zgodne próbki
   całego aktywnego stempla; unknown/mieszane callbacki odmawiają.
2. Nowy actor przesyła własną kopię tożsamości do istniejącego transportu.
   Na HWND ponawia source/member/selectedcountry/panel/binding, fokus,
   pauzę/generation, activity, tooltip/modal i rzeczywisty native picker.
   Wywołuje pełne natywne zdarzenie rzeczywistego przycisku. Nie przepisuje
   SetOrToggle i nie obchodzi disabled. Ta lokalna akcja rozwinięcia nie
   rozpoczyna gry i nie wymaga automatycznej sekwencji.
3. ACK wymaga własnego wyniku transportu oraz świeżego HasValue dla
   `category` i tej samej aktualnej nazwy/Category/Country. Równolegle
   wymagany jest zmierzony forward/reverse stan listy/strzałek oraz
   członkostwo publicznych kart. Sam void, zmiana generation lub nowe
   potomki bez odpowiedniego modelu nie stanowią sukcesu.
4. Po świadomym rozwinięciu odczytać widoczne GetName/GetLink TEXT kart,
   zachowując kolejność oraz fokus nagłówka kategorii. Zwinięcie usuwa jej
   potomków z prezentacji. Nawigacja Góra/Dół/Tab nie wykonuje callbacku.
   Odmowa pojedynczego tekstu pozostawia dalszą nawigację, lecz aktywacja
   nieodczytanej/niepotwierdzonej kategorii odmawia.

## Końcowa weryfikacja przygotowanej wersji

Root wykonał celowany wspólny przebieg: binder — 459, actor — 412,
helper — 155 oraz workspace — 512 sprawdzeń PASS.
Core, ProductionProbe i ContentProbe skompilowano
z Werror. Przygotowana DLL ma SHA256
`7E3E7E11CF057FC0BC855359400DF5AB0AEE3AA2D5475F4F45EBBF84682E1995`.
Wcześniejsze produkcyjne odczyty potwierdziły sześć z sześciu widocznych
nagłówków i 21 z 21 publicznych dzieci. Są to wyniki techniczne, nie ocena
odsłuchowa ani potwierdzenie wykonania Toggle przez dostępność.

Końcowy `build/reports/country-categories-focus-final-38524-20261004.txt`
potwierdził `bootstrap1/binding1/fallback1/actor_surface1/back1`, depth16,
page9=true oraz page10=false. Bieżący focus118 jest rzeczywistym przyciskiem
Romańska, a focus120 jest NULL. Wąski helper dopuszcza jedynie świeżo
potwierdzony przycisk kategorii tego samego panelu, kraju i źródła; target
może być inną kategorią. Pozostałe bramki źródła, modalności, tooltipów,
aktywności i native pickera pozostają wymagane.

Poprawka dotyczyła indeksu przodka w bootstrapie fokusu. Pełna ścieżka
`2/0/0/2/0/0/0/category/0/0` uwzględnia także własny slot korzenia strony:
w ścieżce od przycisku strona jest na indeksie 9, nie 10. Fixture dodaje
dziesięć sprawdzeń tej granicy i nieprawidłowych wariantów. Po tej poprawce
ponowiono wyłącznie binder; inne powyższe udane testy zachowują swój wynik.

Implementacja wysyła pełne zdarzenie kategorii na HWND po świadomym
Enterze, Prawej lub Lewej na nagłówku zgodnie z opisem obsługi. Wynik
wymaga własnego transportu i świeżego dowodu Vars, strzałek/listy oraz tej
samej tożsamości; native void nie jest ACK. Lewa na publicznym dziecku
wyłącznie wraca do jego sprawdzonego nagłówka. Odnośniki i inne akcje dzieci
pozostają wyłączone.

Autor bindera nie uruchamiał gry, RPM, native metod, kompilacji Core lub
testów i nie zmieniał DLL/konfiguracji. Pomiary oraz testy prowadził root.
Root zainstalował Core7E3E po świeżym zeroEU5/exactEXE/manifest4 i ponownym
zero przed copy. Rollback5FC7+manifest `build/inprocess-backups/20261004-050030-049/`
oraz launcher pin7E3E/CheckOnly zweryfikowane. Produkcyjna aktywacja
dostępności, jej ACK/próba odwrotna i użyteczność mowy wymagają oceny NVDA.
SI_INPUT_ACTIONS_ENABLED=0 pozostaje niezależną kwarantanną.

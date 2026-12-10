# Otwarcie Zestawów i brak odbiorcy Escape — 20 października 2026

## Zakres zmiany

Otwarcie istniejącego okna Zestawów otrzymało wynik admission
`POSTED`, `BUSY` albo `REFUSED`. Tylko `BUSY` przed utworzeniem żądania
oznacza niedokończony czysty odczyt. Obowiązuje jeden fizyczny Enter,
pierwotne 300 ms, ten sam właściciel, model/root, lokalna pozycja SAVE,
fokus i generacja pauzy. Nowy klawisz zostaje w kolejce dla zwykłego
kontrolera i anuluje oczekiwanie.

Kontroler Zasad kieruje dokładną lokalną pozycję SAVE do tego mechanizmu
przed ogólnym odczytem ustawień. Przy zajętym głównym widoku zapisuje tylko
zamiar odczytu; kolejny zwykły obieg z pełnym kontekstem wykonuje admission.
Nie ogłasza wtedy, że zajęty widok jest gotowy, nie postuje ani nie odnawia
terminu lub bramki klawiatury. Pozostałe Entery i Escape Zasad zachowują
dotychczasowe ograniczenia.

## Zachowane warunki i własność

Implementacja: `map_rules_preset_admission.h`,
`map_rules_preset_activation.inc`, `map_rules_preset_controller.inc`
oraz kierowanie w `map_rules_edit_controller.inc`.
Zależności pozostają K-READ, K-HWND i istniejący kontrakt MRW.

Lokalny pin jest własną kopią, nie źródłem pozwolenia na aktywację.
Przed postowaniem pozostają pełny bieżący `mrw_read`/final2, porównanie
źródła, dokładny binder OPEN, enabled, powierzchnia i korzenie GUI.
Bezpośrednio przed publikacją jobu ponownie sprawdzane są pierwotny
termin, pin i brak nowego klawisza. Dopiero wtedy powstaje jeden request.
Przycisk nadal przechodzi pełną natywną aktywację na wątku HWND.

Odmowa postowania lub natywnej aktywacji jest terminalna dla tego Entera.
Nie ma replay, ponownego NativePick/Mode ani obejścia modalności.
Sukces nadal wymaga świeżego ACK otwartego okna z zachowaniem kraju,
reguł, Ironmana i katalogu. Błąd lub dispatch bez ACK nie oznacza otwarcia.
Pamięć pinu jest zerowana po zakończeniu/anulowaniu, a job zachowuje
dotychczasowy niezależny czas życia transportu.

Logi `preset_admission_posted`/`preset_admission_refused` zawierają wyłącznie
liczbowy etap 1–10; BUSY nie generuje serii wpisów. Nie zawierają nazw ani
tekstów zestawów. Fixtures kontrolera i aktora rozszerzono o oba miejsca
BUSY, zakończenie przed 300 ms, utratę fokusu/modelu/generacji, nowy klawisz,
spóźniony admission oraz terminalną odmowę.
[Wspólny artefakt C473](../build/reports/lobby-stabilization-artifact-C473560F2899-20261020.json)
przeszedł kompilację Core z Werror i wszystkie 14 celowanych zestawów.
Odpowiednie fixtures: kontroler Zestawów 1111/1111, aktor 132/132,
kontroler edycji Zasad 1287/1287. Są to testy syntetyczne; runtime nowej
obsługi nie jest jeszcze potwierdzony. Zainstalowana wersja pozostaje 94AD.

## Odczyt rejestru Escape na 94AD

[Pomiar MRK](../build/reports/rules-preset-key-resolver-41124-134369316560886153-94AD-20261020-20261020-015830-6129229-95a3b01e9f534cf9a3d5094bfaf410d2.txt)
potwierdził tę samą sesję 49, EXE C0DB i cztery pliki 94AD przed i po
odczycie. Pełne źródło aktywnych Zestawów, dwie próbki i final2 przeszły
w 218 ms; 9054 odczyty, 98562 bajty, bez osiągnięcia limitów. Nie było
wywołań gry, klawiszy, odczytu własnej DLL, nazw ani tekstów użytkownika.

Aktualny SDL Escape ze scancode 41 ma keycode 27. Dla key27/modifiers0
w rejestrze `context+448` nie znaleziono grup ani listenerów. Focus,
capture, receiving i aktywny modal były zerowe. Nie jest to wynik wyboru
przycisku MRW: w tym rejestrze nie ma kandydata.

Istniejące instrukcje `3135A40` przekazują keycode bez zmiany do
`322E3D0`, a końcowy fallback tej funkcji dotyczy tylko Tab. Tym samym
dotychczasowa hipoteza aktora opartego na tym rejestrze nie jest
potwierdzona. Awaryjnie działający fizyczny Escape może korzystać z innego
kontekstu albo globalnego wejścia; zasób Close deklaruje
`use_global_input_instance=yes`. To luka do celowanej analizy rejestracji
i konsumenta globalnego profilu, nie pozwolenie na wywołanie callbacku
lub wysłanie samego eventu 1C.

Zamykanie MRW i rozpoznanie rzeczywistego CUIActionMessagePopup pozostają
osobnymi nieukończonymi kontraktami. Samej flagi 83570CC nie zerujemy.
Pełne operacje zapisu/edycji zestawów nadal czekają na stabilny powrót.

## Mapy akcji i omyłkowo rozpoznana lista tooltipów

Celowana Ghidra w istniejącym TEMP: raporty
`preset-global-input-registration-20261020-dc9e30-57d910.txt`,
`lobby-global-close-and-confirmation-20261020-54b79d.txt` oraz
`lobby-global-close-handler-20261020-c0e0d0-a6c2f8.txt`.
Nie wywoływano opisanych funkcji.

`DC9E30` rejestruje mapy callbacków instancji na +40/+68 oraz własny
wpis w liście priorytetów kontekstu zwróconego przez `31A09C0`.
Instrukcje całego zakresu 6A8 potwierdzają wektor context+1D8,
stride50, owner+0, wskaźnik closure+40 i priority+48. Dla dokładnej
closure VT630E2C0 funkcja E87208 jest krótkim thunkiem virtual+70,
a receiver leży na +18. Początkowa hipoteza uznawała tę listę za rejestr
globalnego wejścia. Dalsza Ghidra `BAA150` i `C323D0` wykazała, że jest to
lista obsługi tooltipów. Nie należy jej utożsamiać z mapami akcji +40/+68
rejestrowanymi wcześniej przez tę samą funkcję. Funkcja kontekstu używa rzeczywistego TLS danego wątku:
TEB+58, slot0, init+4A28/index+47A8 i rekord EXE+75DE0A8+index*16.
Nie wolno utożsamiać go z kontekstem MRW bez sprawdzenia tej drogi.

`DC8FE0` jest bazowym callbackiem close_window: przy dozwolonym stanie
kończy edycję CPdxGuiEditbox albo czyści fokus przez3134940. Sam nie
dowodzi zamknięcia MRW. Pierwsze .pdata1E jest fragmentem; cały sprawdzony
union czterech zakresów ma FD. Z kolei `B9ED10` rejestruje dodatkowy
callback VT62CE988 przez DC9880 z flagą1 (mapa+68). Jego dispatch C0E0D0
ma .pdata57 będące fragmentem. Ghidra użyła większego wcześniejszego
body z niepełnym prototypem; nie jest ono podstawą aktywacji bez pełnej
kontroli instrukcji i bieżącej instancji.

Sampler rzeczywistego confirmation pozostaje niezależny od pełnego MRW,
ponieważ obecny popup może legalnie unieważnić źródło Zestawów. Dwie próbki
i final2 potwierdzają spójność metadanych, nie semantykę rejestru. Brak popupu
w jednym root lub obecność callbacku nadal nie uprawniają do wysłania Escape.

## Pomiar MRG na 94AD — korekta hipotezy

[Pomiar MRG](../build/reports/rules-preset-global-resolver-41124-134369316560886153-94AD-20261020-20261020-022758-4187878-4b0bb413802a4f6f9e975b41833a3441.txt)
zachował sesję49, EXE i manifest4/pliki4/Core94AD przed i po.
Jeden przebieg miał dwie próbki i final2, 235 ms, 26382 odczyty i211227
bajtów. Odczyt nie wykonał żadnego klawisza, wywołania gry ani zapisu.
Oba własne samplery są odrębnymi wynikami od pełnego źródła MRW.
Historyczne nazwy sondy i pól raportu zawierające „global” pochodzą z błędnej
hipotezy o rejestrze klawiatury. Wykonane źródła, hashe i raport pozostają
niezmienione dla zachowania pochodzenia pomiaru.

Rzeczywisty HWND należy do wątku40748; odczyt jego TEB/TLS wykazał
gui_index0 i equality kontekstu `31A09C0` z kontekstem MRW. Lista
priorytetów zawierała jeden wpis -1: closure630E2C0, invokeE50EC0,
bodyE87208, owner równy receiver, receiverVT62EB0D0, virtual+70=BAA150.
Celowana Ghidra `lobby-global-current-handler-20261020.txt` i instrukcje
wrappera BAA150:48 wskazują drogę do C323D0, obsługi tooltipów z pozycją
myszy, czasem i modelem mapy. Jest to rzeczywista instancja tooltipu,
nie odbiorca Escape ani kompletny zbiór odbiorców klawiatury.
W profilu358 akcji istnieje pięć przypisań key27/modifiers0; same numery
ID nie ustalają publicznego close_window lub kolejności jego obsługi.
W lokalnym GUI registry nadal nie ma grup dla tego klawisza.

Samodzielna inwentaryzacja401 węzłów tego samego root nie znalazła
`basic_confirmation_popup`; flaga83570CC była0, jedyny modal ukryty,
fokus i capture zerowe. Nie potwierdza to nieobecności popupu przy
wcześniejszej odmowie Zasad ani we wszystkich kontekstach. Kontrakt
aktywacji confirmation i jego Decline pozostaje niepotwierdzony.

Następny krok to statyczne domknięcie rzeczywistego CInputActionInstance,
konsumenta map akcji +40/+68 i pełnego zdarzenia klawiatury. Nie ponawiać
pomiaru listy tooltipów jako poszukiwania odbiorcy Escape. Nie dodano aktora
wywołującego callback bez pełnej drogi wejścia na właściwym HWND.

## Rzeczywisty stos wejścia — statyka i przygotowany odczyt

Dalsza analiza nie znalazła RTTI o nazwie CInputActionInstance. Potwierdzone
RTTI lambd wskazuje CPdxInputContextManager, `GetStackActionsIds` i
`GetStackAction`. Raporty Ghidry w istniejącym TEMP:
`lobby-stack-action-and-popup-cancel-20261020.txt`,
`lobby-global-property-keyboard-route-20261020.txt` oraz
`lobby-input-property-stack-visitor-20261020.txt`.

`83FF680` wskazuje manager; jego profil jest osadzony od +18. Instrukcje
35144C0 i 350FAB0 potwierdzają tablicę akcji manager+20/strideB8 oraz
mapę ID manager+58. Dotychczasowy odczyt przypisań pozostaje poprawny.
Publiczne `close_window` ma ID 0x97935129 (2543014185), wyliczone z
istniejącego kontraktu hasha 37DC150/37DC290 i sprawdzone na znanych
identyfikatorach. Jest to trzecie ID Escape wcześniejszego MRG. Funkcja
350E300 może dopisywać do internu; nie jest wywoływana przez sondę.

350B000 przechodzi stos manager+0 od końca. Wpis16 zawiera contextID+0,
flagi+4 oraz nieinterpretowany wskaźnik instancji+8. Kontekst rozwiązuje
350FC20 przez mapę manager+80, mask+8C, probe+90; slot12 ma occupancy+0,
ID+4 i signed index+8. Wynik musi wskazywać zgodne ID w tablicy kontekstów
manager+38/stride32. Bit1 flag stosu zatrzymuje przejście dopiero po
rozpoznaniu kontekstu. Sam stos nie rozstrzyga dopasowania zdarzenia.

Instrukcje i Ghidra 35096A0 potwierdzają SDL keydown/up 0x300/0x301,
pełny InputEvent z type+C8=1, key+18, modifiers+1C, state+20 (1/2)
i repeat+24. Najpierw powstaje lista akcji przez 35145B0, następnie
odbiorca pompy dostaje całe zdarzenie przez virtual+10. BAA150 i BA1100
zmierzonej wcześniej VT62EB0D0 nie stanowią tej drogi: pierwsza metoda
obsługuje tooltipy, druga sprząta stan. Nie przyjęto ich za aktora.

Parser publicznego `use_global_input_instance` rejestruje token A9F,
setter3258E70 i runtime key83C7454. Setter przechodzi przez ogólny system
właściwości; nie dowodzi zainstalowania konkretnego listenera. Przygotowana
nowa sonda `rules_preset_input_stack_probe_20261020.c` odczytuje stos,
przypisania i członkostwo akcji w kontekstach, a osobno literalną właściwość
Close z pełnego MRW. Nie czyta nazw. Callback, listener i winner pozostają
niepotwierdzone. Sampler dialogów bada listę ich rzeczywistego właściciela,
nie tylko bieżący root. Dwa odczyty/final2 i świeże piny sesji są wymagane;
wynik runtime nowej sondy należy dopisać po jej wykonaniu.

## MRI20 — spójny pomiar rzeczywistego stosu, 03:02 UTC

[Raport MRI20](../build/reports/rules-preset-input-stack-41124-134369316560886153-94AD-20261020-20261020-030200-7686141-4ded09b5dfb748d4bbe513d697454a82.txt)
potwierdził przed i po tę samą sesję49/PID41124, EXE C0DB, Core94AD,
manifest i cztery pliki. Pierwszy obieg dał dwa zgodne odczyty i final2
obu niezależnych wyników oraz pełnego aktywnego MRW. Czas219 ms,
18462 odczyty/162789 bajtów; brak osiągniętych limitów. Bez wywołań gry,
klawiszy, zapisu docelowej pamięci, nazw lub treści.

- Manager ma15 definicji kontekstów i358 akcji. Pięć przypisań Escape,
  w tym dokładnie jedno dla ID close_window, pozostaje potwierdzonych.
- Na stosie jest jeden wpis: contextID3944559304, flagi0, instancja0.
  Natywny układ mapy ID rozwiązuje go do indeksu4. Kontekst zawiera193
  akcji; close_window nie należy do tego konkretnego kontekstu.
- Runtime key1583 odpowiada rejestracji use_global_input_instance.
  W czterech listach SDataProperty bieżącego Close nie było takiego wpisu.
  Nie odczytano zatem literalnej wartości ani działającego listenera.
- Lista modeli rzeczywistego właściciela dialogów była pusta;83570CC=0.
  W tej chwili nie znaleziono CUIActionMessagePopup w tym właścicielu.

Brak close_window w jednym kontekście nie wyklucza innych dróg
GetStackActionsIds, które osobno sprawdza konteksty przed i po stosie.
Brak wpisu właściwości nie oznacza wartości FALSE ani braku utworzonego
wcześniej listenera: pomiar nie bada jeszcze końcowego rejestru po
przetworzeniu deklaracji. Pusta lista dialogów przy block0 nie wyjaśnia
wcześniejszych odmów Mode przy block1. Sonda ma odczytowy stub fokusu;
nie jest potwierdzeniem możliwości aktywacji z właściwym fokusem.

Nie dodano nowego aktora Escape i nie uznano powrotu za naprawiony.
Na tym kończy się obecny pomiar: dalsza próba dotyczy kosztu tooltipów
i przygotowanego admission OPEN w nowej DLL. Stabilne natywne zamykanie
oraz edycja/zapis zestawów pozostają osobnym niedomkniętym etapem.

## Próba 17D9 — pojedynczy Escape, wyłącznie dane

20 października, użytkownik po otwarciu Zestawów zgłosił po Escape:
„Kontrolka zestawów jest zasłonięta”. [Logi15:12:30 UTC](../build/reports/tooltip-read-cost-evidence-49028-134369820776835771-20261020-151230-5039474-083c8a019f0d4b9abae59177accd068c.txt)
potwierdzają sesję50/PID49028/creation134369820776835771, loaded17D9,
EXE1.0/C0DB, manifest i cztery pliki przed/po. To odczyt własnych logów,
bez pamięciowej sondy, wejścia i natywnych wywołań asystenta.

Token23 otwierania Zasad: dispatch/result7, wiek32ms. Token24 otwierania
Zestawów: pełny Pick trafił dokładnie wskazany przycisk, native_rejection0,
dispatch32ms/result7. Sam dispatch nie jest ACK otwarcia; kolejne żądanie
zamknięcia przeszło własny świeży stan i drzewo MRW.

Token25 po Escape,15:12:06.347 UTC: entered16/state16/tree31ms,
native_rejection5, result3 = ACT_OCCLUDED. Pick target21598c18400,
root2153c4d0900, hit21857f44800 — trafiony widget jest inny niż Close.
Native/repeat/dispatch mają UINT32_MAX = etap niewykonany, expired_reason0,
age31ms. Punkt, prostokąt i lokalne współrzędne są zachowane w raporcie
jako surowe IEEE32. Nie zmieniano ani nie zgadywano geometrii.

Zgodnie z kolejnością istniejącego kodu odmowa nastąpiła przed
NativeBlock/Mode i wysłaniem zdarzenia przycisku. W tej próbie nie był
to timeout, brak Mode ani pozytywnie rozpoznany popup. Tożsamość trafionego
widgetu nie została zmierzona; nie przypisujemy go lobby na podstawie
historycznej sesji94AD. Nie rozstrzygnięto świeżo przyczyny transformacji,
kolejności lub rzeczywistego zasłonięcia. Wynik nie uprawnia do pominięcia
Pick ani do innego aktora Escape.

Na polecenie użytkownika obecnie tylko zbieramy dane. Nie zmieniono kodu,
nie kompilowano, nie instalowano ani nie rozpoczynano kampanii.

Po tej odmowie użytkownik potwierdził powrót do obszarów Zasad przez
Ctrl+Shift+F12 → jeden natywny Escape → Ctrl+Shift+F12 → Tab. To wynik
użytkownika na obecnej17D9, a nie ACK odrzuconego CLOSE25, próba nowego
aktora lub dowód tożsamości natywnego odbiorcy. Dalsza pojedyncza próba
Escape dotyczy osobno samych Zasad; nie ponawia zamknięcia Zestawów.

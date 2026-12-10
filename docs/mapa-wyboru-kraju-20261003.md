# Wejście do mapy wyboru kraju — 3 października 2026

## Zakres i bieżąca sesja

Użytkownik zlecił rozpoczęcie dostępu do pełnej mapy. Pierwszym sprawdzalnym
krokiem jest frontendowe lobby wyboru kraju: rozpoznanie aktywnego ekranu,
rzeczywista zakładka listy krajów i Wstecz, bez uruchamiania kampanii.
Pełne dane krajów, wyszukiwanie i mapowe informacje są następnymi krokami;
ten dokument nie potwierdza ich dostępności.

Przed startem CheckOnly potwierdził zamkniętą grę, EXE SHA256
`C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`
i manifest czterech własnych plików w bieżącej instalacji Steam.
Po nowej jednorazowej zgodzie terminalowej bez reguły prefiksowej uruchomiono
PID6848/creation134355259238397806, 18:32:03.839UTC.
Na początku tej próby zainstalowany był CoreA23E421D…035E6B. Proxy2s/60s narrow
oraz kwarantanna SI_INPUT_ACTIONS_ENABLED=0 pozostają. Kolejna instalacja525
i poprawka212 są opisane na końcu; początkowy pomiar dotyczył jeszczeA23.

Użytkownik przeszedł dostępną drogą Nowa gra → Wybierz dowolny kraj i potwierdził
„Mapa jest otwarta”. Samą zapowiedź rozpoznania mapy oceniamy oddzielnie;
nie wynika ona z tej odpowiedzi. Ładowanie trwało długo: pierwszy odczyt
`map-route-first-6848-20261003.txt` miał ready0, a późniejszy odczyt1.
Własny log PID został ponownie użyty po historycznym teście; wpisów sprzed
18:32:03.839UTC nie należy przypisywać tej sesji EU5.

## Źródła i odczyt żywego stanu

Publiczne definicje GUI i lokalizacji: `build/reports/map-access-gui-contract-20261003.md`.
To dowód deklaracji, nie bieżącej widoczności. Kontrakty binarne są osobno
potwierdzone celowaną Ghidrą w istniejącym projekcie TEMP zgodnego EXE oraz
niezależnymi instrukcjami: `map-access-native-ghidra-20261003.txt`,
`map-access-return-vars-ghidra-20261003.txt` i wnioski
`map-access-native-contract-20261003.md`. Nie tworzono nowej kopii EXE.

Własna sonda RPM `native/map_access_probe.c` odczytała dwa stabilne grafy
wyłącznie od typowanego LobbyView. Raporty:

- `build/reports/map-route-native-6848-20261003.txt`: niezależny handlerphase1,
  LobbyViewtype1297, właściciel UGUI, jego warstwa i korzeń;
- `build/reports/map-access-tree-6848-20261003.txt`:1625 stabilnych węzłów,
 278 stabilnie odczytanych metadanych przycisków, zero nieodczytanych.

Odczyt nie obejmował TEXT/EDIT ani danych konta, nazwy profilu, zapisów lub
ich payloadów. Nie wywoływał metod gry, nie generował wejścia, nie pisał
do gry i nie wykonywał skanu sterty. Pojedyncze pointery z raportu nie są
adresami do zachowania w produkcji; każda akcja musi ponownie wyznaczyć graf.

Zmierzony model ma VT647BAA0/secondary647C570, backlink do bieżącego handlera,
nazwę lobbyview i dostarczony typed record1297 tego samego modelu.
Drugi rekord375 jest prywatnym GameLobby; sama tożsamość rekordu nie jest
zgodą na czytanie jego payloadu ani na użycie layoutu LobbyView.
Właściciel6020 oraz _layer_/_root_4120 należą do jednego kontekstu.
Duża warstwa ma ponad256 potomków; istniejący menu reader256 nie jest
kontraktem tego lobby.

## Kontrolki wejścia

Wstecz: lobbyview.child14 → row → child0 → row.child0 → outerBUTTON.child0.
Rzeczywistym aktywnym targetem jest inner BUTTON, bez potomków, flags6000.
Pełny confirmevent A08 ma GoBack236A370 i HideGameRules791DD0, w tej kolejności.
Samo wywołanie GoBack z workera jest wykluczone.

Lista krajów: lobbyview.child14 → row.child4 → row.child2, BUTTONflags4000.
Nie ma innerBUTTON: dwa potomki są ikoną i podpisem. Pełne zdarzenie zawiera
HideGameRules791DD0, HideModsView791E50 i Vars.SetOrToggle1848560.
Pełne wiązanie potwierdził `map-literals-6848-20261003.txt`: argumenty
literal48 są dokładnie tab i country_list, descriptor75C46C8, inline tags3/12,
indeksy0/1; Vars ma getter E301E0 i dependency375. Nie czytano treści podpisu
ani danych GameLobby. Nativeevent zachowuje całe zdarzenie, nie wywołuje Vars
bezpośrednio z workera. Oba stabilne bindingi przeszły odczyt.

Lista lobby_country_list jest obecnie pod ukrytym prawym podpanelem;
zmierzony cały łańcuch ma4038/4008/4028. Lewy panel bieżącego kraju też
jest ukryty. Nie należy odczytywać tych potomków jako aktualnie widocznego
kraju lub ogłaszać pustej listy. Otwarty stan musi mieć własny odczyt
i próbę odwrotną po świadomym przełączeniu.

## Przygotowywany mechanizm

MapDocument i akcje są niezależne od historycznego Menu.
W pierwszym Core525 świeże Back/Tab pozostawały dostępne przy nieznanym stanie
listy, lecz LIST wtedy odmawiał. Poprawka212 rozdziela nieznany stan panelu
od dowiedzionego przycisku i nie przypisuje nieobserwowanego wyniku. Lokalny
map_picker pozwala512 tylko dla dokładnej świeżo dowiedzionej
warstwy LobbyView, bez globalnej zmiany menu256 lub obcinania drzewa.
Pełny event wykonuje wspólny aktor na wątku HWND z ponowną tożsamością,
fokusem, modalnością, NativePick i warunkami managera. Wynik void nie jest ACK.

Pierwszy Enter na Wstecz zapowiada powrót, drugi w15s potwierdza na tych
samych danych; zmiana fokusu, pauza, pozycji lub modelu anuluje potwierdzenie.
Ewentualny dodatkowy modal gry wymaga osobnego rozpoznania i wyboru użytkownika.
JominiMultiplayerEndPreparationConfirmation dotyczy rozpoczynania, a nie
powrotu: nie używać jego Confirm. Ostateczny sukces Wstecz wymaga opuszczenia
tego lobby i świeżego stabilnego menu, nie zaniku samej listy.

Nie dodaje się capture, remapu, stałego procesu pomocniczego ani OCR.
Kod zintegrowano. Produkcyjna sonda `map-production-6848-20261003.txt`
potwierdziła loaded3/closedlistknown1, oba bound/surface/commonstate1,
wszystkie formaty1 i stable1, bez nativecalls lub prywatnych payloadów.
Core52566475264CD3E336F28C7AEEAB151FE43D7A185B243648A89DED042A077DAC
oraz sonda mają Werror. Celowany przebieg: picker43/content246/binding271/
activation27/controller197/input718/transport1394 PASS. Pierwszy bindingfixture
odmówił mp_snapshot z powodu dzieci wskazujących stary syntetyczny parent;
skorygowano wyłącznie fixture i dokończono przerwany zakres, bez ponawiania
już zaliczonych testów. Wyniki techniczne nie są oceną NVDA.
Po odpowiedzi „Zamknięte” updater sprawdził brak procesu, EXE i manifest4,
a następnie zainstalował wyłącznie Core525. Backup A23+manifest:
`build/inprocess-backups/20261003-211138-697/`. Launcherpin525/CheckOnly PASS.
PID6848 zakończony, nowa próba NVDA oczekuje na osobną zgodę startu.

Po nowej jednorazowej zgodzie terminalowej bez prefix wystartował PID4688,
creation134355283315338021, 19:12:11.533UTC. Użytkownik poproszony o dostępne
Nowa gra → Wybierz dowolny kraj, a następnie Home → Dół → Enter na Lista krajów.
Użytkownik odpowiedział „Lista krajów powinna być otwarta”; bez startu kampanii.

## Otwarta lista i poprawka blokady tooltipu

Własny log potwierdził MAP_LIST/token3 na wątku HWND33300 o19:36:14.272UTC,
age62ms/result7. Nie jest to ACK rezultatu. Po otwarciu wystąpił terrain tooltip
w context1CC oraz nieznany jeszcze wektor stanu panelu; po8s był timeout.
Graf `map-list-open-tree-4688-20261003.txt` ma2180 stabilnych węzłów i15 wierszy.
Otwarte flagi6020,4020,4020,4000,4020,4020,4020 nie są jeszcze produkcyjnym
kontraktem visible: nie wykonano odwrotnego pomiaru w tej samej instancji.

Nowy `map_popup.inc` dopuszcza tylko dokładnie pojedynczy zmierzony
CountryMapTooltip_terrain/CPdxGuiContainer656D6E8, flags4000, origin0/flag1,
pod tym samym special root/context, z reciprocal unique children i dwiema
stabilnymi próbkami. Publiczna definicja nie dowodzi przezroczystości;
NativePick(special)==NULL przy celu nadal musi przejść na wątku HWND.
Pozostałe popupy/modalność/fokus/capture zachowują odmowę.

Tożsamość i aktywność LIST są niezależne od stanu panelu. Nieznany stan
ogłasza instrukcję przełączenia bez przypisania otwarcia/zamknięcia.
Własne żądanie unknown→knownclosed potwierdza tylko bieżący zamknięty stan,
nie causal ACK wcześniejszej zmiany. Unknown→unknown pozostaje timeoutem,
bez automatycznego retry. Wstecz wymaga świeżego frontendu i menu.

Core212431FEE244860012CD4C187CF84E12A50510719F38027797689E014212781A i sonda
produkcyjna Werror gotowe, jeszcze niezainstalowane. Popup264/content246/
activation28/controller256 PASS. Pierwszy popupfixture miał błędny trigger
mutacji8B zamiast16B; poprawiono tylko test i dokończono zakres.
RPM `map-production-popup-fix-4688-20261003.txt` na nadal działającej525:
oba bound/surface/commonstate/pickerpreflight1, stable1, nativecalls0.

## Źródło pełnej logicznej listy

Celowana Ghidra `map-country-list-getters-ghidra-20261003.txt` oraz instrukcje
potwierdzają właściwą przestrzeń LobbyListCountries, handler+F88 i kontener
CPdxArray<CCountry*,int> w source+3F8/count+404/stride8. Wyniki kontraktu
kontenera nie dowodzą reprezentacji elementu Country ani setterów wyboru.

Własna sonda `map_country_probe.c` wykonuje tylko dwa ograniczone RPM snapshoty.
`map-country-source-4688-20261003.txt`: runtime context100/result17/Country13/
sort147; supplied sort i handler wskazują ten sam rzeczywisty sourceVT6390B08,
fallback0. Array ma1714 stabilnych exact CCountry/secondary8. GUI materializuje15;
nie traktować1714 jako liczby grywalnych krajów ani15 jako pełnej listy.

Pierwszy exact supplied Country/tag2 zawiera metadane descriptor75C47E8,
wartość121 w+8 oraz RVA393BB60 w+28. Pierwsze48B sklasyfikowano numerycznie,
bez dereferencji tych słów, stringów albo interpretacji jako ID/view.
Nazwy/gettery/wybór wymagają dalszego ustalenia ABI. Nie było nativecalls,
TEXT/EDIT/prywatnych payloadów, zapisu gry ani skanu sterty.

Po tym odczycie instrukcje/RTTI (`map-country-tag2-contract-20261003.md`)
i odrębna celowana Ghidra (`map-country-ref-ghidra-20261003.txt`, cztery
complete=true) identyfikują75C47E8 jako SAnyType<TPdxRef<CCountry>>.
393BB60 dekoduje inline/heap i przekazuje pełny DWORD ref do745470.
Ten resolver indeksuje CountryDB dolnymi24bitami, sprawdza Country+10==ref
i może zwrócić fallback8354508. Sam true393BB60 nie dowodzi prawidłowego kraju.
Nie wywoływano żadnej z tych funkcji; nie ma jeszcze żywego dowodu
ref→DB→Country→membership ani odczytu nazw pełnego źródła.

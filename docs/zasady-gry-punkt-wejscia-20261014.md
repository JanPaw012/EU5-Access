# Zasady gry w lobby — punkt wejścia, 14 października 2026

Użytkownik14 października potwierdził otwarcie tego panelu naCoreF853,
powrót Escape i działającą nawigację. Zgłosił też powtarzaną nazwę panelu.
Nowszy [odczyt i zmiana reguł](zasady-gry-odczyt-i-zmiana-20261014.md)
obejmuje poprawkę mowy i pomiar otwartego panelu; instalację/NVDA podaje
najwyższy STATUS. Poniżej zachowano datowane badanie minimalnego wejścia.

Root 14 października potwierdził zamkniętą grę i zgodny EXE SHA256
`C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.
Odczytano zasoby w instalacji
`C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V`.
Nie używano starego PID ani adresów jako bieżących pinów. Poniższy kontrakt
natywny pochodzi z zakończonej celowanej Ghidry roota; nie jest pomiarem gry.

## Rozpoznana statyka

| Deklaracja | Potrzebny kontrakt | Granica dowodu |
| --- | --- | --- |
| `multiplayer_lobby.gui:5072–5080`, typ `button_tab_rules` | Zdarzenie obejmuje kolejno `OpenGameRules`, `HideModsView`, `GameLobby.Vars.SetOrToggle('tab','GameRules')`. | Znamy kolejność z GUI; brak świeżego wiązania aktywnego przycisku i potwierdzonego skutku. |
| `multiplayer_lobby.gui:5122–5147`, dwa użycia typu | Osobne warianty dla aktywnej i nieaktywnej wartości `Vars.tab`; aktywny wariant ma dodatkowe `onclick HideGameRules`. | Nie zakładać jednakowego skompilowanego zdarzenia obu wariantów ani ponawiać Toggle. |
| `game_rules.gui:1–9,33–39` | Okno `game_rules`, kontekst wejścia `frontend`, warstwa `game_rules`; jego przycisk zamknięcia deklaruje `JominiGameRules.Hide`. | Nazwa, warstwa i deklaracja nie dowodzą bieżącej widoczności, aktywności ani wyczyszczenia `Vars.tab`. |
| `multiplayer_lobby.gui:6728–6732`, `close_right_tabs` | Wariant zasad jest zależny od `Vars.tab=GameRules`; wykonuje `HideGameRules`, potem `Vars.SetOrToggle('tab','GameRules')`. | To druga trasa zamknięcia. Nie utożsamiać jej z samym `JominiGameRules.Hide` bez ABI i odczytu skutków. |

Nazwa kontekstu wejścia `frontend` w GUI nie zmienia lobby w trasę idlera
FrontEnd. Własność wątku nadal wymaga właściwego, świeżego grafu lobby.

Obecne [wiązania mapy](../native/map_binding.inc) rozpoznają `HideGameRules`
w pełnych zdarzeniach listy krajów i powrotu. [Wiązanie Graj](../native/map_start_binding.inc)
również zawiera HideRules, lecz razem z czterema dalszymi akcjami. Nie jest
to wejście do zasad ani bezpieczny sposób ich zamknięcia. Wcześniej
potwierdzony wspólny aktor przycisku nie potwierdza nowego celu, jego
callbacków, modelu ani aktywności.

## Natywny kontrakt z Ghidry roota

Root 14 października zbadał zgodny EXE C0DB…3683EF w istniejącym TEMP.
Raporty `game-rules-open-close-20261014.txt` i
`game-rules-loader-20261014.txt` pozostają w
`%USERPROFILE%\AppData\Local\Temp\eu5-ghidra-static`.
Nie kopiujemy do projektu zdekompilowanych ciał.

- `OpenGameRules 729E40` i `HideGameRules 729E80` pobierają controller
  z `PTR[8382498].app+558`. Primary VT641E1F8, secondary przy+10
  VT641E638, window przy+28. Te adresy wymagają świeżego pinowania.
- Pełny `RefreshRulesSelection 1E333E0:148` przebudowuje listę przy+58,
  capacity+60/count+64 i przegląda aktywne przekazane obiekty. Ta funkcja
  nie rozpoczyna kampanii; nie zastępować całej operacji samym Show.
- `RulesWindowSupply 1E33010:151` dostarcza primary controller do okna
  przez `3141900(window,0,primary,&type83529A8,1)`. Rejestrację typu
  potwierdza `1E36450:1DE`. Wiązanie właściwego okna musi odczytać aktualny
  typeID; nie wystarcza jego nazwa lub spodziewany numer.
- Show `99DA80:14` i Hide `975650:14` kończą się `30DCEA0(window,bool,0)`.
  Nie wywołujemy tych skrótów bezpośrednio; aktywacja zachowuje pełne
  zdarzenie właściwego przycisku. Sam powrót void nie potwierdza widoczności.

To zamyka statyczny trop wejścia/wyjścia i supply. Bieżące pointery,
aktywny wariant, widoczność, modalność i skutek pozostają do pomiaru.

## Co faktycznie zmierzono wcześniej

[Cztery obszary mapy](mapa-cztery-obszary-20261004.md) obejmują drzewo,
zakładki kraju, treść i przyciski Graj / Lista krajów / Wstecz. Nie obejmują
obsługi zasad. [Snapshot lobby z 3 października](../build/reports/map-access-tree-6848-20261003.txt)
jest odczytowy (`native_calls=0`, `focus=0`), ale zachowuje również pełne
metadane zdarzeń kandydatów zasad. Identyfikacja wynika z wrapperów i
świeżo przejrzanej deklaracji, nie z nazwy schowanego `show_settings`.
[Pomiar czterech obszarów z 4 października](../build/reports/country-panel-four-areas-22292-20261004.txt)
potwierdza pięć zakładek kraju i wiązanie Graj, bez aktywacji zasad.
[Powrót do menu](powrot-z-mapy-menu-20261003.md) dotyczy wyjścia z mapy;
nie dowodzi powrotu z każdego osobnego panelu.

Root 14 października ustalił łańcuch rejestracji `OpenGameRules`:
`436C0 → 791DB0 → 729E40`. To pozwala wskazać konkretne historyczne
kandydaty i zestawić je z powyższą Ghidrą. Ścieżki poniżej
są indeksami dzieci **względem ownera lobby node0**, a nie całego GUIroot:

| Cel w PID6848 | Ścieżka owner-relative / node | Metadane zdarzenia i stanu |
| --- | --- | --- |
| Aktywny wariant Rules, tab0 | `[14,0,4,0,0]`, node276 | A08/action0: `791DB0 → 791E50 → 1848560`; osobny vector310/count1: `791DD0`. Flags4018, hidden_chain1. |
| Nieaktywny wariant Rules, tab1 | `[14,0,4,0,1]`, node277 | To samo A08/action0, vector310 pusty. Flags4000, hidden_chain0. |
| Lista krajów, sibling2 | `[14,0,4,0,2]`, node278 | A08/action0: `791DD0 → 791E50 → 1848560`; inna expression Vars. Flags4000, hidden_chain0. |
| Krzyżyk zasad w lobby | `[17,1]`, node61 | A08/action0: `791DD0 → 1848560`, callbacks2. Flags4008, hidden_chain1; parent node18 ma flags4038 i children5. |

Wspólna droga topbar: node0 → child14/node15 → child0/node51 →
child4/node116 → child0/node196. Node196 ma cztery dzieci; Rules zajmują
indeksy0/1, a już obsługiwana Lista krajów pozostaje indeksem2. Oba zdarzenia Rules mają callbacks3,
VT630B4B0/dispatch E75C20, owner_same1, single-mode, brak confirm/before/
pending. Ich końcowa expression `1848560` jest też tą samą expression,
którą zachowano przy krzyżyku node61; dependency type375, args1, literals2,
argument wrapper E301E0. Raport nie odczytał zawartości literałów: dokładne
`tab`/`GameRules` nadal wymagają świeżego proof. Enabled pozostawiono
nieinterpretowany. Historyczne flags/hidden_chain oraz stałe adresy nie
dowodzą obecnej widoczności ani pozwolenia na aktywację.

## Przygotowany binder i odłączone fixtures

[map_rules_binding.inc](../native/map_rules_binding.inc) udostępnia
`mgr_button_binding_sample(const MapDocument*,BOOL closing,MpButtonBinding*)`
oraz podwójny `mgr_button_binding(doc,closing)`. Open przyjmuje wyłącznie
child1 świeżego `MPP_TAB_ROW`, close — owner[17][1]. Sprawdzane są
reciprocal path, context, alpha oraz flags przodków, single-mode, cały
uporządkowany event, brak obcych grup (w tym310), confirm/before/pending,
właściwi ownerzy callbacków i GameLobby dostarczone dopiero w ownerze lobby.
Model musi odpowiadać `doc.vars.model`, jego recordowi i świeżemu typeID.
Wynik odmowy jest zerowany.

Prywatny dla modułu parser odczytuje tylko dokładne publiczne literały
`tab`/`GameRules` z indeksami0/1. Zachowuje rozpoznany PdxString inline,
indirect oraz heap, wymaga zgodnej długości i terminatora. Nie próbuje
interpretować innych payloadów. Open nie dopuszcza dodatkowego onclick
aktywnego tab0; callbacki to791DB0/791E50/1848560, close791DD0/1848560.
BYTE actionD0 jest odczytywany i porównywany; nie zgadujemy enabled z jego
paddingu. Enabled, fokus, modalność i zasłonięcie nadal potwierdza aktor.

Binder wymaga `map_binding.inc` i jego wcześniejszych zależności:
`MapDocument`/`MapLayout`/`MpPathNode`, `StBindingNode`, `AmBindingVector`
oraz wspólnych czytników. Root umieszcza include po `map_start_binding.inc`.
Close otrzymuje **nowy świeży MapDocument po Open**, nie snapshot sprzed
otwarcia. Zachowano ścisły `mp_binding_layout_current` z `ng_lobby_ready`;
nie dodano session-only fallbacku. Binder nie przypisuje stanu okna Rules
ani ACK; ten dowód daje osobny view i aktor.

[map_rules_binding_selftest.c](../native/map_rules_binding_selftest.c)
korzysta z pełnego istniejącego `MpbFixture`, rzeczywistego typed owner/root/
controls proof i layer z274 dziećmi. Dodaje własne pełne bufory przycisków
Rules oraz close-holder. Podstawiane są wyłącznie istniejące granice
metadata EXE; nie ma stałego TRUE dla źródła. Cases obejmują pozytywne
open/close, kolejność i właściciela callbacków, obce grupy, literały,
przodków, obcy/early-final model i mutacje między próbkami. Dla reuse
`map_binding_selftest.c` odracza nowe Rules binding/view/activation i
odmawia ich aktora przez własny stub; istniejących wiązań nie rozszerza.
Root wykonał celowane testy opisane na końcu dokumentu.

## Minimalna droga do sprawdzalnej obsługi

1. Zachować jako cel powrotu to samo lobby, wybrane państwo z pełną
   referencją/providerem oraz pozycje czterech obszarów. Przygotować pozycję
   „Zasady gry” w obszarze Przyciski dopiero po rozpoznaniu rzeczywistej
   kontrolki. Samo przesunięcie pozycji nie zmienia gry.
2. Przed jednym zdarzeniem Enter potwierdzić aktualny wariant przycisku,
   pełne uporządkowane callbacks i literały, source/model/session, widoczność
   całej drogi, enabled, brak obcej modalności, zasłonięcia oraz fokus.
   Aktywacja na rzeczywistym HWND; bez wywołania pojedynczego modelu zamiast
   pełnego zdarzenia i bez automatycznego ponowienia po timeout.
   KnownClosed dopuszcza jeden pełny event nieaktywnego wariantu;
   KnownOpen w obrębie własnego żądania przechodzi do świeżo potwierdzonego
   panelu bez ponownego Toggle. Nowa próba otwarcia już otwartego panelu odmawia.
   Stan nieustalony daje odmowę.
3. Otwarcie uznać dopiero po świeżej zmianie GUI/modelu: właściwy panel zasad
   jest widoczny i przypięty do tej sesji, stan `Vars.tab` odpowiada wybranej
   trasie, a wybrane państwo się nie zmieniło. Sam void, dispatch lub
   `Vars.tab=GameRules` nie wystarcza. Pierwszy pomiar ograniczyć do wejścia,
   tytułu i rozpoznanej kontrolki powrotu; pełną listę reguł mierzyć później.
4. Escape ma zamknąć wyłącznie panel zasad. Wybrać jedną faktycznie
   rozpoznaną trasę zamknięcia po zbadaniu jej ABI/skutków; nie łączyć obu
   na zapas. ACK wymaga zamkniętego panelu, spójnego `Vars.tab`, ponownie
   dostępnego lobby i tego samego państwa. Dopiero wtedy przywrócić własną
   pozycję i ogłosić powrót. Zamkniętej listy krajów nie otwierać w tle;
   zachowane pozycje nie zastępują świeżego dowodu jej stanu.

Plan zachowuje [uzgodnienia klawiatury](uzgodnienia-obslugi.md#mapa-wyboru-kraju).
Nowy panel wymaga osobnego routingu/surface guard; nie należy ogólnie
rozluźniać odmowy mapy podczas jego otwarcia. Utrata fokusu, źródła lub
tożsamości kończy oczekiwanie bez odtwarzania wejścia. Graj nie jest
domyślnym kolejnym krokiem; reset, Ironman, zmiana reguł i operacje presetów
pozostają poza tym planem wejścia/powrotu.

## Implementacja i sprawdzenia14 października

Nowe map_rules_view/binding/activation/controller są częścią Core.
Wejście w Przyciski: End → Góra wybiera Zasady gry; Enter wysyła jedno
pełne zdarzenie. Dopiero świeży panel/Vars/tab/kraj daje „Otworzono panel”.
Escape lub Enter aktywuje rozpoznany krzyżyk lobby z Hide i wyczyszczeniem
Vars. Świeże zamknięcie daje „Wrócono do wyboru państwa”. Fokus na Zasady
gry; rzeczywista lista krajów pozostaje zamknięta, bez automatycznego Toggle.
Inne pozycje obszarów pozostają zapamiętane. Zasady/presety nie są czytane
ani zmieniane; nie wywołano Graj lub Ready.

Kontroler zachowuje własność pending do odbioru wyniku. Timeout8s,
utrata fokusu lub pauza nie ponawiają akcji; późny widoczny panel pozwala
na jawny powrót, bez ogłaszania spóźnionego sukcesu. Nieznany stan zwalnia
klawiaturę i informuje o odmowie. Cały event, enabled, picker i ponowna
walidacja należą do istniejącego aktora HWND. Odczyt ACK sprawdza także
gotowość właściwego przycisku następnego kierunku i niezmieniony kraj.

Core `-Wall -Wextra -Werror` PASS. Celowane fixtures:

- [Wiązania zasad310](../build/reports/map_rules_binding_selftest.20261014.txt),
  [widok207](../build/reports/map_rules_view_selftest.20261014.txt),
  [kontroler158](../build/reports/map_rules_controller_selftest.20261014.txt),
  [aktor110](../build/reports/map_rules_activation_selftest.20261014.txt).
- [Obszary1106](../build/reports/map_workspace_selftest.20261014.txt),
  [kontroler mapy539](../build/reports/map_controller_selftest.20261014.txt),
  [bazowe wiązania271](../build/reports/map_binding_selftest.20261014.txt),
  [nawigacja816](../build/reports/inprocess_navigation_selftest.20261014.txt),
  [transport2010](../build/reports/tester_activation_selftest.20261014.txt).

To dowody techniczne, bez uruchomienia gry i odsłuchu NVDA. Pierwszy błąd
kompilacji dotyczył zależności współdzielonego fixture; po odroczeniu
nieużywanych actorów test bindera przeszedł. Nie rozluźniano warunków
produkcji w odpowiedzi na ten błąd. Ciała funkcji gry pozostały w TEMP.

Po tych testach CoreF853 zainstalowano po świeżej kontroli zamkniętej gry,
EXE i manifestu4. Kopia doFEC5: `build/inprocess-backups/20261014-003839-451/`.
Start27 po osobnej jednorazowej zgodzie, lokalnie14 października00:39;
PID29588/creation134364047864544645, załadowany CoreF853 potwierdzony.
Nie otwierano Zasad gry automatycznie i nie uruchamiano kampanii.
Brak pierwszego logu tooltipów przed próbą użytkownika jest oczekiwany.

**Następny krok:** użytkownik chce najpierw tooltipy na nowej DLL. Potem
jeden pomiar Zasady gry → powrót, bez kampanii. Potwierdzenie zamknięcia,
niezmienionego państwa i odzyskanego lobby będzie próbą odwrotną.

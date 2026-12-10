# Audyt kontrolek lobby SP i Zasad — 18 października 2026

Zakres tego podzadania: odczyt zasobów zgodnej instalacji, istniejących
kontraktów i kodu dostępności. Bez wyszukiwania krajów, uruchamiania EU5,
wywołań gry, nowego pomiaru procesu, kompilacji, testów lub zmian produkcji.
Nie kopiowano GUI ani zdekompilowanych ciał funkcji do projektu.

## Pochodzenie i granica dowodu

W tym podzadaniu ponownie odczytano bieżącą ścieżkę EXE:
`C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe`,
długość142660216, FileVersion1.0, SHA256
`C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.
Manifest `build/inprocess-install.json` ma Active i cztery wpisy, CoreD0C4.
To świeży odczyt dysku/manifestu, **nie nowa kontrola załadowanych modułów
lub wszystkich czterech hashów instalacji**. Bieżący proces i stan użytkowy
opisuje STATUS. Wersja1.0 pochodzi z zasobu PE, nie identyfikuje wydania gry.

Odczytano rzeczywiste `game/in_game/gui/multiplayer_lobby.gui`,
`game_rules.gui`, pomocnicze `shared/buttons.gui` i `hud_bot.gui`.
Wnioski porównano z istniejącym
[kontraktem zasobowym lobby](../build/reports/map-access-gui-contract-20261003.md),
[wejściem Zasad](zasady-gry-punkt-wejscia-20261014.md),
[panelem Zasad](zasady-gry-wszystkie-zakladki-i-panel-20261015.md)
i kodem `map_workspace`, `map_rules_*`, `map_start_*`.
Dzisiejszy audyt nie podnosi dawnych adresów/PID do aktualnych pomiarów.
Deklaracja GUI nie dowodzi bieżącej widoczności, enabled lub zasłonięcia.

## Istotne brakujące wejścia w wariancie SP

`LobbyViewButtons` jest użyty w dodatkowym topbarze lobby. Jego omawiane
kontrolki nie mają nadrzędnego warunku ograniczającego cały typ do MP.
Nie znaleziono ich binderów lub tras nawigacji w naszych plikach `.inc`.

| Cel | Zasobowy kontrakt | Co trzeba potwierdzić przed aktorem |
| --- | --- | --- |
| Losowy kraj | `multiplayer_lobby.gui:4731`, `GameLobby.SetRandomPlayableObserverCharacter` w pełnym zdarzeniu przycisku. | Rzeczywisty outer/inner cel i jego pełny event manager; supplied GameLobby, wybrany wariant trybu, świeże native enabled i picker na HWND. Wynik to nowy rzeczywisty wybór/provider/fullref oraz publiczna nazwa po ACK, a nie sam dispatch. Nazwa API nie dowodzi algorytmu lub skutków losowania. |
| Obserwator | `:4765,4779`, `GameLobby.ToggleObserve`; nadrzędny i action enabled zależą od `CanToggleObserve`, stan checkboxa i podpis od `LobbyView.IsObserver`. | Osobno związać outer i wewnętrzny checkbox; nie wysyłać obu, bo oznaczałoby podwójny Toggle. Potrzebne obecny model trybu i odwrotna próba, pełny compiled event, warunki natywne HWND oraz ACK zmiany trybu i wyboru. Nie utożsamiać flags lub nazwy z bieżącym stanem obserwatora. |
| Wyczyść obserwowany kraj | `:4809`, `LobbyView.ClearPreSelected`; zadeklarowana widoczność wymaga IsObserver, HasSelectedPlayable i braku IsPreparationLobby. | Callback musi pochodzić z dokładnego żywego BUTTON i supplied LobbyView; odczyt preselection przed/po, poprawny pusty wariant bez starego kraju/tekstu. Nie wywoływać dla zwykłego wybranego kraju ani na podstawie samego istnienia widgetu. |

Te trzy cele zmieniają wybór lub tryb. Nie są ruchami w odczytowej liście.
Główna zmiana nie może polegać na wywołaniu samej metody modelu zamiast
pełnego zdarzenia kontrolki. Przed nowym zachowaniem potrzebny jest kontrakt
potwierdzenia użytkownika; drugi Enter dla skutków zmiany wyboru/trybu jest
konserwatywną propozycją, nie stwierdzeniem już uzgodnionej klawiatury.

## Pozostałe deklaracje — znaczenie dla obecnej warstwy

- Dwa warianty `subtab` (`:4857,4930`) ukrywają/pokazują natywny panel
  aktualnego kraju przez `selected_country`/`not_selected_country`.
  Nie wybierają innego kraju. Nasze obszary zakładek i treści już udostępniają
  dane tego panelu; nie stwierdzono nowej treści wymagającej osobnej pozycji.
  Nie ma potrzeby dodawać duplikatu sterującego układem ekranu, aby czytać
  istniejące informacje. Ewentualna przyszła aktywacja wymaga oddzielnego
  bindera Vars i świeżego ACK widoczności; nie jest równoważna ruchowi Tab.
- Pięć sortów `name`, `difficulty`, `country_type`, `population`,
  `unique_content` (`:4258–4278`) należy do **LobbyCountryListWidget**,
  czyli prawej listy wszystkich krajów. To nie lista graczy. Typ
  `sort_by_key_button` (`shared/buttons.gui:2407`) używa supplied
  `FilteredSortedList.GetSortKeyButton`, lewy event `SortKey.Sort`, stan
  `IsSortedBy` i kierunek `IsSortedInDescending`. To brak natywnego wejścia,
  ale własne drzewo geograficzne nie przedstawia się jako ta płaska lista
  i jego porządek nie wymaga wykonania sortu gry. Nie łączyć tego z pominiętym
  wyszukiwaniem. Right ToggleAll jest odrębnym warunkowym eventem.
- Banner DLC (`:419,447`) ma `ShowDLCView(GameDLC.Self)`. Może pojawiać się
  w SP oraz przy wybranym kraju; osobne okno ma Close i warunkowy OpenURL.
  Nie jest przełącznikiem aktywacji DLC. Brak jego czytnika/aktora lobby;
  nie otwierano go ani nie badano skutków w tej próbie.
- Selektor trybu mapy i legenda (`:6243–6330`, typy w `hud_bot.gui`) są
  osobnymi wejściami mapy. Deklaracje obejmują `MapMode.SetMapMode`,
  `SetDefaultMapMode` i Vars legendy. Nie są konieczne do obecnego wyboru
  kraju przez drzewo i nie stanowią obsługi kampanii.
- Zakładka multiplayer, hostowanie, hasło/nazwa sesji, gracze, zaproszenia,
  chat, OOS, MP Ready i host StartLobbyGame są osobnymi wariantami. Nie
  badano ich payloadów i nie dodajemy ich do obecnego zlecenia SP.
  `ToggleShowEnabledDLCs/Mods` jest w panelu wymagającym HasServerInfo;
  nie jest brakującą zwykłą kontrolką bieżącego SP bez serwera.

## Zasady gry — istniejące i dodatkowe kontrakty

Warianty pojedynczej reguły mają już binder i aktora: pełne
`GuiGameRule.Prev/Next` → `ApplySettingsAndIronman`, świeży supplied member
{rule,setting}, wariant w choices oraz ACK modelu i GUI. UI używa Lewa/Prawa
i dwóch Enterów; to istniejący kod, nie potwierdzenie dzisiejszej próby zmiany.
Odczyt wszystkich zakładek i dodatkowych pozycji jest już połączony.

Dotychczas tylko odczytowy dodatkowy panel ma poniższe oddzielne akcje:

| Cel | Pełna kolejność z deklaracji / wariant |
| --- | --- |
| Ironman | ToggleIronmanStatus → ApplySettingsAndIronman; IsIronmanAvailable i etap przed rozpoczęciem gry. |
| Domyślne zasady | ResetAllToDefaults → ApplySettingsAndIronman; host i etap przed rozpoczęciem. |
| Wybór zestawu | dropdown GetRulePresets; **onselectionchanged** OnSelectPreset → ApplySettingsAndIronman. Wymaga pełnego kontraktu dropdown/model/index; nie traktować jak zwykłego click ani bezpośredniego settera. |
| Otwórz zapis zestawu | ShowPresetWindow → SetPresetSaveName. To przejście do osobnego okna `game_rules_preset`, nie samo zapisanie pliku. |
| Usuń wybrany zestaw | DeletePresetAtIndex(GetSelectedPresetIndex); HasValidPresetSelected. |
| Edycja nazwy w oknie zapisu | `preset_name_edit`, max240, GetPresetSaveName i OnPresetSaveNameEdit; nazwy wyłącznie prywatną mową/edytorem, bez logowania. |
| Zapisz / nadpisz | Dwa warianty zależne od HasPresetWithName; SavePreset → ApplySettingsAndIronman → HidePresetWindow. Pusty nowy tytuł jest disabled. Nadpisanie wymaga jawnego potwierdzenia skutku. |
| Usuń według nazwy w oknie | DeletePresetWithName(GetPresetSaveName), warunkowe HasPresetWithName. |
| Anuluj okno zapisu | HidePresetWindow; potwierdzony powrót do tych samych Zasad, bez zapisu. |

Osiągnięcia w nagłówku są statusem/tooltipem, nie znaleziono osobnego eventu
przełączenia. Nie dodawać im wymyślonego działania. Wewnętrzny krzyżyk
JominiGameRules.Hide nie zastępuje rozpoznanego krzyżyka lobby, który także
czyści `Vars.tab`. Scrollarea i pozycje poza viewportem nadal wymagają
osobnego potwierdzonego przewinięcia; dotychczas zasłonięty Prev/Next odmawia.
Pełne Alt+T tego okna pozostaje osobnym kontraktem źródła.

## Graj — brak nowej zmiany w tym podzadaniu

Istnieją `map_start_binding.inc`, `map_start_activation.inc` i obsługa w
`map_workspace.inc`: singleplayer/Wait0/backlink; dwa Entery w15s z nazwą
kraju; pełne HideRules → HideMods → Vars.Clear(tab) → ControlSelected → Ready
na HWND. To inna gałąź niż host StartLobbyGame. `mps_preparation_changed`
potwierdza tylko zmianę przygotowania, nie wczytaną dostępną kampanię.
Nie wykonano startu i nie zmieniono tej trasy. Ponieważ znaleziono inne
brakujące kontrolki SP, warunek użytkownika „jeśli nie ma innych” nie jest
spełniony; nie przygotowujemy teraz dalszego Graj.

## Następny wąski pomiar odczytowy — propozycja

1. Świeże EXE/manifest/moduł/PID/creation i jawny wariant SP/Wait0,
   bez uruchamiania lub automatycznego otwierania czegokolwiek.
2. Wąski produkcyjny `mp_controls_snapshot` ustala owner/model/context oraz
   `MPP_LEFT_ROW`. Odczytać tylko maksymalnie7 bezpośrednich pozycji tego
   wiersza i ich maksymalnie2 poziomy potomków (limit32 węzły), bez tekstu.
   Nie wyprowadzać indeksów Losowy/Obserwator z kolejności zasobów.
3. Dla rzeczywistych BUTTON zebrać wyłącznie metadane ścieżek i eventów:
   VT/flags/parent/context/count, nagłówki A00/A08, tryb single/confirm,
   action codes, callback/function/wrapper RVA, supplied dependency types
   i równość właściciela/modelu. Dokładne publiczne API wyznacza skan PE.
   Nie czytać arbitralnych literałów, edytorów, nazw ani pól profilu.
4. Dwa zgodne pełne odczyty/finalne RPM. Zakończyć przy utracie tożsamości
   albo przekroczeniu limitu; najwyżej5s dla próby. Właściwe metadane są
   ograniczone liczbą węzłów, callbacków i argumentów; pełny licznik RPM
   obejmuje także produkcyjną kontrolę korzeni oraz dwie końcowe kontrole.
   Odczyt może jedynie wskazać kandydatów. Native enabled/picker/HWND,
   skutki i próba odwrotna pozostają wymagane przed aktywacją.
5. Rejestracje/gettery/body kandydatów ustalić celowaną Ghidrą zgodnego EXE
   i sprawdzić instrukcjami; nie wywoływać getterów z sondy. W szczególności
   nie zgadywać pól IsObserver/CanToggleObserve z nazw lub flags.

Uzgodniono rozłączny zakres z agentem panelu Zasad. Wspólny nowy własny
skaner `tools/rules_panel_targetscan_20261018.py` ma profil `--profile lobby-sp`
dla dokładnych8 publicznych nazw priorytetowych SP; raport zawiera tylko
numeryczne rejestracje/.pdata/calls/lea i nazwy API. W tym podzadaniu nie
uruchamiano skanera; root ma przejrzeć go przed wykonaniem. Nie ma obecnie
nowego działającego czytnika/aktora tych trzech kontrolek do próby NVDA.

Przygotowana, jeszcze nieuruchomiona w tym podzadaniu sonda
`native/lobby_sp_extra_probe_20261018.c` ma osobny punkt wejścia, bez PDB,
historii cache, prywatnych ciągów lub dostępu do pozostałych trybów dawnej
sondy. Używa tego samego scaffold RPM i produkcyjnych czytników co
`tooltip_map_source_probe.c`. Jeden lokalny RDS obejmuje typowane korzenie,
SP/Wait0/backlink, wiersz i do32 węzłów w trzech poziomach pod wierszem.
Limit to5s/100000 odczytów/4MiB dla całego RPM wraz z finalizacją; przy
przekroczeniu liczby węzłów raport jawnie oznacza niekompletność. Metadane
węzłów są wypisywane dopiero po udanym `rds_finish`. Żaden wynik nie jest
dowodem widoczności, native enabled, fokusu lub prawa do aktywacji.
Osobne wrappery Build/Read z datą20261018 niczego nie uruchamiają podczas
przygotowania; Read przypina PID38748/creation, EXE, manifest4, hashe
czterech własnych plików i załadowany Core przed/po jednym odczycie.

## Statyka SP po audycie zasobów —18 października

Root uruchomił przejrzany profil `lobby-sp`; własny raport
`build/reports/lobby-sp-targets-20261018.json` zawiera tylko metadane
rejestracji i granic funkcji z PE/.pdata/Capstone, bez instrukcji lub
dekompilowanych ciał. Wskazane w nim cele zbadano Ghidrą w istniejącym TEMP
`eu5-ghidra-static/game-rules-lobby-actions-20261018.txt`. Poniżej własne
wnioski, bez kopii plików gry. To statyka, nie próba aktywacji ani NVDA.

- Random: rejestracja116ED0 → wrapperE2F8D0 → modelDD1980. Model przegląda
  losową kolejność kandydatów i stosuje kilka predykatów. Może nie wybrać
  nikogo; przy powodzeniu aktualizuje preselection LobbyView+68/+70,
  wysyła powiadomienie i może przesunąć widok. Sam dispatch nie potwierdza
  wyboru lub zmiany kraju kontrolowanego przez gracza.
- GameLobby.ToggleObserve:117050 → E2F910 → DD1CA0. Zależnie od flag i
  zawartości może otworzyć dodatkowe potwierdzenie przez2C25220/2C24E80/
  2C25850 zamiast wykonać prostą zmianę; druga gałąź dochodzi doDD1E90.
  Nie wolno automatycznie zatwierdzać nowego okna ani pomijać tej gałęzi.
- CanToggleObserve:118490 → E30040 → DD1FE0. Obejmuje bieżące globalne
  warunki oraz lokalnego gracza uzyskanego przez2C44D70 z global83823E0.
  Nie zastępujemy tych warunków jednym bitem widgetu lub samym SP.
- LobbyView.IsObserver:2F3060 →2369FF0 →6F2CF0. Zwraca bit0x20 w+28
  lokalnego gracza z2C44D70; przy null zwraca false. To osobny model od
  handlera związanego z LobbyView. Pozostałe rejestracje tej samej nazwy
  dotyczą innych kontekstów i nie są dowodem ABI tego panelu.
- LobbyView.ToggleObserve:2F3120 →236A030 →2365B80. Wysyła sekwencję zdarzeń,
  zmienia stan obserwatora handlera i czyści preselection+68/+70.
  To inny callback od deklarowanego GameLobby.ToggleObserve przy przycisku;
  nie używamy go jako skrótu pomijającego właściwe zdarzenie.
- ClearPreSelected:2F3AD0 →236A3F0 →DCABD0;
  HasSelectedPlayable:2F23B0 →23699F0 →2364D60. Oba krótkie cele nie miały
  granic .pdata w raporcie; wrapper nie dowodzi całego układu lub skutku.
  Przed readerem/ACK potrzebna celowana weryfikacja instrukcji tych liści.

Następne ograniczone sprawdzenie: rzeczywiste callbacki32 węzłów aktualnego
SP, a następnie dopasowanie pełnego zdarzenia i supplied dependencies.
Widoczność/aktywność/zasłonięcie na HWND i niezależny świeży wynik nadal
pozostają warunkami aktora, również dla przycisku z ukrytego potomka.

## Uzupełnienie pomiaru i granicy Obserwatora

Root wykonał świeże, przypięte odczyty18 października: SP23 węzły,
RDS1724 zakresy/final2, brak zmiany zależności; odczyt trybu947 zakresów/
final2. Raporty `lobby-sp-extra-38748-134367496735580201-20261018.txt` i
`lobby-sp-state-38748-134367496735580201-20261018.txt` w `build/reports`.
Pierwszy wykazał rzeczywiste callbacki E2F8D0/E2F910/236A3F0 oraz D0=99;
to stempel BYTE, nie bool aktywności. Drugi: serviceVT62914B0,
local-playerVT647D790, contentVT6646738, jeden gracz/jedno dopasowanie,
observer0, GameLobby9A8=0, preparation0, membership3484=1. Nie eksportowano
currentID, nazw lub danych formularzy. To jeden bieżący wariant SP.

Ta kombinacja wchodzi w dodatkowe potwierdzenie `ToggleObserve`, dlatego
przygotowany aktor jawnie odmawia tego wariantu przed callbackiem do czasu
osobnego kontraktu modala. Nie podmienia go na prostszy callback LobbyView.
Przygotowano pełny event Losowy/Clear, immutable source/selected/mode proof,
dwa Entery15s i odrębny świeży ACK nowego wyboru/empty. Źródła oraz fixtures
nie są same dowodem działania NVDA; wynik kompilacji i instalacji podaje
bieżący STATUS prowadzony przez root.

Rzeczywista deklaracja `main_menu/notifications/game.txt:29` wiąże
`toggle_observe_blocking_country` z `gui/notifications/jomini_message.gui`
i oknem `jomini_message`, modal all/layer confirmation. Nie jest to tester
ToolDialog. Istniejące account/DLC readers potwierdzają ogólną rodzinę
JominiNotification/controller; nie dowodzą automatycznie tego wariantu.

Ghidra w TEMP `lobby-confirm-preset-flat-20261018.txt` oraz
`lobby-observer-callbacks-20261018.txt`, przy dodatkowych granicach CFG:

- DCABD0:10 czyści LobbyView+68=0/+70=UINT32_MAX;
  2364D60:13 wymaga niepustej pary. Nowy kontrakt domyka wcześniejszy brak.
-2C44D70:88 szuka bieżącego gracza w service+498/count4A4 według ID4B0
  i entry+50. Reader wykonuje ograniczony RPM z final2; nie wywołuje locka
  ani gettera. Zmierzony wariant SP ma dokładnie jeden wpis.
-2C25180:5F zapisuje publiczny klucz notyfikacji do PdxString+DB0 i jego
  hashDWORD+DC0.2C25850:159 kopiuje elementDC8 do kolejki pod lockiem;
  sam nie dowodzi pokazania HWND.7492D0 przenosi `std::function`.
- VT631D8A0/+10→E64060:9 to callbackB prowadzący doDD1E90:D8,
  właściwej dodatkowej logiki ToggleObserve. VT631D768/+10→E64020:F
  to callbackA prowadzący do LobbyView.virtual38 przez GameLobby+18;
  nie jest operatorem niszczenia lub alokacji.
- DD1CA0 umieszcza B w std::function+CA0/pointerCD8, A w+D20/pointerD58.
  Copy2B923A0:15D zachowuje osobno pointery C98/CD8/D18/D58/D98.
  Nie ustawiono tu znanego z DLC OnDecline+D18. Początkowe robocze etykiety
  Accept/Decline w raportach metadanych nie są dowodem roli; narzędzia używają
  teraz neutralnych nazw A/B. Roli+D58 nie ustalono.

Pozostaje ustalić świeżą instancję/type/model i własność dokładnego modala,
jego pełny OnDecline/OnAccept, publiczny odczyt, wynik i bezpieczny powrót.
Zwykły `mp_snapshot` celowo odmawia pod aktywnym modalem; nie osłabiono go.
Potrzebny będzie osobny proof niezmienionego lobby za tym jednym własnym
modalem. Aktualny priorytet użytkownika to pełny płaski widok i native sort;
ten otwarty kontrakt nie oznacza zakończonej obsługi Obserwatora.

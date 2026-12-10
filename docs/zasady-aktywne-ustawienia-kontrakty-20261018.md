# Aktywne ustawienia Zasad — kontrakty, 18 października 2026

Kod przygotowany do wspólnej DLL, bez wymiany instalacji. Użytkownik rozszerzył zakres o warianty
reguł, ustawienia panelu i brakujące kontrolki lobby; następnie wybrał płaską
listę kraju jako podstawowy widok, z natywnym sortowaniem i zachowaniem drzewa.
Nie uruchamiać ani nie testować Graj. Bieżący artefakt i następny krok w STATUS.

## Pochodzenie

Zgodny EXE C0DB888D…, sesja38748/creation134367496735580201 i załadowany D0C4
potwierdzone przed i po sondach. Raporty liczbowe w build/reports:

- rules-panel-binding-38748-134367496735580201-20261018.txt — cztery przyciski;
- rules-preset-metadata-38748-134367496735580201-20261018-v2.txt — 22 węzły
  zamkniętego okna, jeden edytor; final2, bez tekstów i nazw zestawów;
- lobby-sp-extra-38748-134367496735580201-20261018.txt i lobby-sp-state-38748-134367496735580201-20261018.txt;
- rules-panel-targets-20261018.json, rules-panel-cfg-metadata-20261018.json
  oraz lobby-sp-fixed-cfg-metadata-20261018.json — metadane PE/Capstone;
- lobby-confirm-targets-20261018.json i lobby-observer-cfg-metadata-20261018.json.

Ghidra12.1.4, zgodny stored program, celowane funkcje bez autoanalizy.
Raporty game-rules-panel-actions/flags-defaults/lobby-actions-20261018.txt,
lobby-confirm-preset-flat-20261018.txt i lobby-observer-callbacks-20261018.txt
pozostają w istniejącym TEMP eu5-ghidra-static. Ciał nie kopiowano do projektu.
V1 preset metadata odmówił na nieznanym callbacku scrollbara; V2 rozróżnia
znaną klasę od nieznanej i nie interpretuje storage nieznanej klasy.

## Ironman i reset

Pełny onclick Ironmana ma dwa callbacki: ToggleIronmanStatus7920D0 i Apply787610.
Toggle zmienia controller+70. Odczyt WouldBeIronman6F2C70 uwzględnia dodatkowo
eligibility6F25F0, więc sam bit nie dowodzi widocznego stanu.

Reset ma pełny action callback Reset1E34D00 i Apply787610. Reset model1E33530
korzysta z GetDefaultRuleSetting1E425C0:27E. Domyślna wartość nie musi być
pierwszym wariantem; getter ma ABI borrowed setting*(rule*) na HWND.
Przygotowany aktor odczytuje go dwukrotnie dla każdej rzeczywistej reguły,
sprawdza dokładne członkostwo wyniku i po getterach ponownie cały model.
Nie utrzymuje scope RPM podczas native call. Każde wywołanie ma oryginalny
termin, tożsamość i wątek; błąd native zeruje wyniki i wyłącza aktywację.
Nie wywołuje Reset ani Apply bezpośrednio. ACK sprawdza wszystkie reguły,
także spoza bieżącej zakładki, selected=-1 i świeży dokument/panel.

K-MODEL/K-ACTION/K-HWND/K-READ: binder przypina physical supplied-chain
do konkretnego controller, pełne grupy i kolejność callbacków. Action+D0
jest surowym znacznikiem właściwości, nie obliczonym BOOL enabled
(runtime ma też99). Uprawnienie nadal wymaga native mode, blocked/picker,
widoczności, fokusu, przodków i pełnego zdarzenia na HWND.

Panel UI: dwa Entery w15s dla zmiany Ironmana/resetu; ruch, Escape, BUSY,
zmiana źródła/generacji lub błąd mowy unieważniają zamiar. Sam odczyt
i zmiana pozycji nie zmienia gry. Enter panelu nie jest odraczanym czystym
odczytem. Spacja zachowuje funkcję odczytu nazwy i wartości.

Fixtures (sztuczne usługi/własny RPM, bez EU5/NVDA): binder135, model92,
aktor265, panel UI337, istniejący UI1127 i aktor wariantów130 — PASS.
Końcowe sprawdzenia po integracji oraz artefakt podaje STATUS; rzeczywista
aktywacja i ocena NVDA pozostają do wykonania.

## Zestawy zasad

Show/Hide/Shown1E32750/760/770: controller+E0; bit nie dowodzi modala.
Rzeczywisty game_rules_preset ma VT6565C10, confirmation layer i edytor
preset_name_edit VT656DE80. Getter3163500, setter323AFE0. Prywatny draft
jest controller+C8; sondy nie odczytują jego zawartości.

Footer: DeleteName1E34E00(GetSaveName1E34F60); New Save lub Overwrite mają
pełne SavePreset1E34D80 → Apply787610 → Hide1E356E0, Close ma Hide.
Wybór wiersza zarządzania zmienia draft, a nie bieżące reguły. Dropdown
wyboru zestawu ma odrębny OnSelectPreset1E353A0 z Apply.
Dispatch, Hide ani sam void nie potwierdzają zapisu/usunięcia. Backend+120/+160
ma różne VT i wspólny type-erased adapter858930. Ghidra i instrukcje dowodzą,
że przenosi kontynuację przekazaną w R8; nie buduje dialogu ani nie czyta
backendObject+38. Szczegóły i V6 edytora w [kontrakcie zestawów](zasady-presety-kontrakty-20261018.md).
Przygotowane są wyłącznie minimalne otwarcie i powrót; wybór, edycja,
save/overwrite/delete pozostają niepodłączone. Usuwanie daje jawną odmowę
przed potwierdzeniem, bez pozornej zapowiedzi gotowej akcji.

## Pozostałe lobby

Random E2F8D0 → DD1980, Observer E2F910 → DD1CA0 i Clear236A3F0 → DCABD0
są pełnymi rzeczywistymi kontrolkami. Random może wylosować ten sam kraj,
więc dispatch nie jest potwierdzeniem zmiany. Clear zeruje provider+68
i ustawia fullref+70=-1; jest odrębną widoczną kontrolką obserwatora.

Obecny SP z DLC3484 i bez observer przechodzi przez własne potwierdzenie
toggle_observe_blocking_country, jomini_message/confirmation. Callback
VT631D8A0+10→E64060 prowadzi do DD1E90 i jest w model+CD8; drugi
VT631D768+10→E64020 jest w+D58 i wywołuje LobbyView VT+38. D18 nie jest
tu potwierdzonym własnym callbackiem odmowy. Wczesne robocze nazwy
Accept/Decline w metadanych nie stanowią dowodu semantyki. Przygotowany guard
wstrzymuje tę gałąź do własnego kontraktu modala; nie omija potwierdzenia.

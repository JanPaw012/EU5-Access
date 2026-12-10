# CUSTOM tooltipy ze źródeł kontenerowych — kontrakt, 19 października 2026

## Wynik i granica dowodu

[Pomiar źródeł Dyplomacji V45](../build/reports/country-diplomacy-source-45604-134368441771887268-91C9-20261019-v45-20261019-021130-4147886-f6ae26e6a501482fb9d8d7831d856354.txt)
przy zainstalowanej 91C9/start45 dał dwie spójne próbki i final2: 191 węzłów,
15 źródeł CUSTOM, brak źródeł BUTTON w tym zbiorze. Trzy nagłówki mają
VT6315CE8; organizacja i 11 pozycji relacji mają VT656D6E8. To metadane tej
sesji, bez odczytu nazw, editorów lub treści tooltipów. Sonda jawnie nie dowodzi
logicznego członkostwa wiersza, fokusu ani prawa do aktywacji.

Zasoby wskazują `SimpleContextualTooltipType` dla relacji oraz
`InternationalOrganization_tooltip` dla organizacji. CUSTOM na kontenerze
nie jest zwykłym tooltipem tekstowym przypisanym do IMAGE.

Odmowa obecnego własnego ROOT wynika z exact TEXT whitelisty w silniku.
Nie oznacza, że rekord gry wymaga TEXT: fabryka C348E0 tworzy rekord 0x38,
a C34CE0 zapisuje jego source+28 z ogólnego kandydata. GetTooltiped zwraca
ten widżet. Istniejące dowody: [model ROOT](../build/reports/tooltip_engine_root-model-contract-20261008.md),
[wspólny model dziecka](../build/reports/tooltip_engine_game-child-contract-20261008.md#extratooltipinfo-i-contextmenu)
oraz C348E0/C34CE0 w istniejących raportach Ghidry w TEMP. Nie zmieniamy ABI.

## Osobny wariant ROOT_NOACTION

Źródło może zostać dopuszczone tylko jako dokładny, rozpoznany kontener,
którego pełne RTTI wyklucza CPdxGuiPushButton. Dla VT6315CE8
[odczyt PE/RTTI](../build/reports/tooltip-widget-rtti-20261019-020020-747830-267e1de6.json)
potwierdza jedną bazę CPdxGuiWidget i brak PushButton.
[Osobny odczyt RTTI kontenera](../build/reports/tooltip-container-rtti-20261019-021505-130238-f4f6594f.json)
potwierdza to samo dla VT656D6E8, z pełną czteroelementową hierarchią i
offset/cdOffset=0. Są to dowody statyczne zgodnego EXE, nie wynik tooltipu.
Sama nazwa CPdxGuiContainer lub dawna obserwacja tego VT w tooltipie terenu
nie wystarczyłaby.

C33590 sprawdza dynamic_cast CPdxGuiWidget do CPdxGuiPushButton przed
rozwiązywaniem UIAction. Brak tej bazy wyklucza tę gałąź dla exact kontenera.
Osobne prefab AnyAction nadal musi być świeżo nieobecne. Źródłowy Any/Extra
musi mieć dotychczasowy rozpoznany domyślny callback; brak dowodu daje odmowę.

Pozostają pełne dowody źródła i jego logicznego modelu, context/path/canvas,
definition→prefab, oryginalnego cache/ownera/seriala, borrowed modeli,
noAction prefaba, opóźnienia, ukrytego stanu i bezczynności. Warunki muszą
obowiązywać przed fabryką i po niej, podczas publikacji oraz DocCurrent.
Dokładny sourceVT musi być zachowany w proofie/bindingu: przejście między
dwoma dopuszczonymi klasami nadal jest zmianą tożsamości.

## Dwa wspólne miejsca silnika

W [tooltip_engine.inc](../native/tooltip_engine.inc) połączono ten sam
wariant w dwóch funkcjach:

- `tte_root_game_preflight`: zamiast samego TEXT wymagać dokładnego ROOT
  noAction proofu. Pozostałe kontrole i każde ponowne preflight pozostają.
- `tte_game_binding_sample`: ROOT sprawdza source.source tym samym proofem
  i zapisuje exact klasę; TYPED nadal wymaga TEXT w actual_text.

Drugie miejsce jest konieczne również po udanym otwarciu. Korzystają z niego
readback po fabryce, `tte_read_prefab`, `tte_game_binding_current`, release
oraz `tte_document_current`. Zmiana tylko preflight otworzyłaby drogę do
fabryki, ale dalszy odczyt nadal odmawiałby na TEXT. Wspólne current i pełne
porównanie bindingu muszą wykrywać zmianę kontenera, Any lub modelu.

Nie poszerzamy typed dziecka, body TEXT, literalnego TooltipText ani captured
visibility TEXT. Zawartość kontenerowego prefaba nadal odczytuje dotychczasowy
parser z kompletnymi warunkami; DATA, UIAction, nieznane callbacki i wiele
nieobsługiwanych sekcji nadal odmawiają całego dokumentu.

## BUTTON odłożony

W V45 global UIActionID8415CB8 miał wartość 0; taki odczyt sam nie dowodzi
zainicjalizowanego identyfikatora ani braku akcji. Aktualne 15 źródeł nie
potrzebuje tego wariantu. Nie dopuszczamy BUTTON i nie wywołujemy getterów
UIAction w celu zapytania o ich istnienie. Pasywna droga borrowed NULL przez
31427D0 wymagałaby oddzielnego kontraktu inicjalizacji i całej stabilnej
ścieżki supply+F8/parent+F0; nie jest częścią tego wdrożenia.

Implementacja jest w [DLL6C7C](../build/reports/preset-diplomacy-access-artifact-6C7C72DBEB34-20261019.md):
Core Werror i silnik578 PASS, wspólny przebieg6708 PASS. Fixture wykonuje
pełny bind/read/current obu klas, zmiany VT między dozwolonymi klasami,
Extra/AnyAction i zachowane odmowy typed non-TEXT. Fabryka jest jawną usługą
zastępczą fixture; runtime treści i ocena NVDA pozostają niepotwierdzone.
6C7C zainstalowana w start47; próba body jeszcze niepotwierdzona.
Nie powtarzać testów po tej aktualizacji dokumentu.

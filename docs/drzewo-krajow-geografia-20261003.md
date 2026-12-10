# Możliwość drzewa krajów według geografii — 3 października 2026

**Historyczny etap oceny możliwości.** Użytkownik następnie zlecił wykonanie
drzewa przed instalacją DLL. Bieżący kod, Ghidra, pomiar1714 geografii oraz
testy i stan instalacji: [implementacja](drzewo-krajow-implementacja-20261003.md).
Poniższe braki i propozycje opisują stan przed tym zleceniem.

Użytkownik zapytał o własne drzewo Kontynent → Subkontynent → Kraj oparte
na obecnej liście. Technicznie jest wykonalne w prezentacji wewnątrz DLL.
Istniejące drzewo Osiągnięć potwierdza sposób obsługi Prawa/Lewa/Góra/Dół,
lecz jego dwupoziomowy model i limity nie są gotowym modelem geografii.
Nie dodano ani nie zainstalowano nowej funkcji; zmiana badawczej dokumentacji,
bez kompilacji/testów, startu gry i nowych odczytów procesu.

## Potwierdzone źródła

Świeży SHA256 zainstalowanego EXE: C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF.
Publiczne zasoby odczytano bez kopiowania plików gry do projektu:

- `game/in_game/map_data/definitions.txt`: zagnieżdżona geografia; np.
  europe → western_europe → scandinavian_region → niższe podziały → locations.
  To hierarchia mapy, nie bieżące przypisanie państw do grup.
- `game/main_menu/localization/polish/region_names_l_polish.yml`: osobne
  sekcje i polskie nazwy kontynentów/subkontynentów. Podział gry może różnić
  się od potocznej geografii; nie zastępować go własną listą współczesnych państw.
- `game/in_game/gui/multiplayer_lobby.gui:3085`: publiczny łańcuch
  GameLobby.GetSelectedCountry.GetCapital.GetName.
- `game/in_game/gui/shared/country_tooltips.gui:580`: Country.GetCapital.GetName.
- `game/in_game/gui/cooltip.gui:3628`: Location.GetSubContinent.
  Nazwa LocationMapTooltip_continent też używa GetSubContinent; sam podpis
  obiektu nie dowodzi odrębnego gettera kontynentu.
- `game/in_game/gui/attribute_columns/continent.gui` i `subcontinent.gui`:
  odrębne modelowe role InteractionTarget.GetContinent/GetSubContinent.

Obecny odczyt source1714 exact Country jest niezależnie zapisany w STATUS
i map-country-source-4688-20261003.txt. Nie dostarcza jeszcze publicznych nazw
wszystkich elementów ani geografii i nie dowodzi, że wszystkie są grywalne.
Zasobowe nazwy metod nie ustalają ABI ani aktualnej poprawności stolicy.
W dotychczasowych raportach nie ma potwierdzonego binarnego/live łańcucha
Country → stolica/Location → subkontynent → kontynent.

## Proponowana prezentacja i brakujący dowód

Propozycja: jeden kraj w gałęzi wynikającej z położenia jego bieżącej stolicy,
według podziału EU5. Ułatwia znalezienie państw o terytorium w kilku obszarach.
To propozycja asystenta, nie uzgodniona jeszcze przez użytkownika polityka.
Kraj bez potwierdzonej stolicy/geografii wymaga jawnego stanu nieustalonego;
nie zgadywać grupy według nazwy, tagu lub współczesnego odpowiednika.

Prawa rozwija grupę, Lewa wraca do rodzica/zwija, Góra/Dół czytają widoczne
elementy. Rozwijanie i nawigacja nie zmieniają wyboru kraju w grze. Enter
na kraju może dopiero użyć osobno potwierdzonej rzeczywistej akcji wyboru;
nie rozpoczyna kampanii. Obsługa Left/Right dla mapy nie jest jeszcze dodana.

Przed zasileniem drzewa należy powiązać nazwy oraz typowane odczyty stolicy
i geografii w zgodnym EXE (celowana Ghidra i instrukcje), a potem sprawdzić
żywe referencje/stan przynależności. Nie potrzeba OCR ani stałego pomocnika.
Najpierw pozostaje instalacja i próba gotowej poprawki LIST/Wstecz z najwyższego
STATUS; prośba o zamknięcie gry nadal oczekuje na odpowiedź użytkownika.

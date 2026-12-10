# Odczyt wszystkich zakładek i dodatkowych pozycji Zasad — 15 października 2026

Użytkownik odroczył instalację85E7 i zlecił odczyt pozostałych reguł.
Doprecyzował: wszystkie zakładki oraz dodatkowe pozycje, np. Ironman
i zestawy zasad. Wspólny CoreD0C4 zawiera to rozszerzenie oraz
[poprawkę przodków tooltipu i oczekiwania odczytu](tooltipy-przodkowie-i-odczyt-zasad-20261015.md).
Instalacja i jedna następna próba wyłącznie w STATUS.

## Reguły wszystkich zakładek

Prefab game_rules_for_tab/GetSettings jest wspólny dla trzech stron.
General/MP/Flavour różnią się aktywną stroną i flagą filtra widocznych
wierszy. Czytnik nie ma stałej listy nazw reguł. Nadal wymaga rzeczywistego
supplied member{rule,setting}, pełnej stabilnej listy wariantów i dokładnej
ścieżki TEXT nazwy, wartości oraz opisu.

Próba na F9F9 odmówiła stage17 w Historycznych. Układ był zgodny;
blokowały dwa bogatsze opisy czarnej śmierci, z publicznymi odnośnikami
DISEASE/SITUATION. Wcześniejszy formatter miał węższą listę typów.
[Czytnik](../native/map_rules_content.inc) korzysta teraz z istniejącego
tt_document_parse wyłącznie dla rozpoznanego tekstu reguł i panelu:
zachowuje widoczne podpisy/akapity, usuwa znane znaczniki, nie otwiera linków.
Nieznane kontrolki/ikony lub uszkodzona składnia nadal odmawiają.
Rzeczywiście pusty opis jest dopuszczony; nazwa i wartość pozostają wymagane.
Nie filtrujemy edytorów ani nazw zestawów pobieranych z modelu.

[Sonda runtime](../build/reports/rules-tree-32092-134364926635368500-20261015.txt)
na PID32092/creation134364926635368500, zgodnym EXE i załadowanym F9F9:
aktywny page2, komplet14 reguł, wszystkie14 par wiązań Prev/Next i trzy
wiązania zakładek rozpoznane odczytowo. Końcowy stan2/tożsamość zgodne.
General10 był zmierzony wcześniej; MP ma ten sam prefab, ale nie wykonano
osobnego przełączenia/pomiaru tej strony. Nie wywołano aktorów ani getterów.
Nie jest to wynik odsłuchu nowej DLL ani próba zmiany reguł.

## Ustawienia panelu i zestawy

[Osobny czytnik](../native/map_rules_panel.inc) zbiera Ironman i osiągnięcia
z rzeczywistych TEXT nazwy/stanu. Odczytuje też podpis wybranego zestawu
oraz etykiety przycisków przywrócenia domyślnych zasad, zapisu i usunięcia.
Osobne ścieżki uwzględniają jawny TEXT resetu i domyślny TEXT pozostałych
przycisków. Ukryte elementy gospodarza są pomijane przed odczytem treści.
Nie utożsamiamy ich podpisu lub flag z gotowością natywnej aktywacji.

Ghidra12.1.4, zgodny EXE, istniejący projekt TEMP, wszystkie wybrane cele
complete=true; niezależne instrukcje potwierdzają:

- GetRulePresets2A5120→1E34E40→6C51D0: wektor kontrolera+80, stride8;
- GetSelectedPresetIndex2A58C0→1E35580→1E32780: indeks+C0;
- GetSelectedPreset2A57E0→1E353E0→1E33BC0: element8 przy poprawnym
  indeksie, inaczej adres pola+78. Czytnik nie pobiera nazwy z pola zastępczego;
- GuiGameRulePreset/Name2A6180→1E35960: wskaźnik elementu wskazuje obiekt,
  którego CUTF8String nazwy leży przy+8. Nie wywołujemy tych metod.

Raporty i ciała wyłącznie w %USERPROFILE%\AppData\Local\Temp\eu5-ghidra-static:
game-rules-extra-register/model/data-bounds/leaf-bounds-20261015,
game-rules-preset-data/name/name-bounds-20261015 oraz selected-data.
Indeks/nazwy wymagają pełnego modelu, bez duplikatów, limit128, stabilnych
dwóch próbek. Wybrana nazwa musi zgadzać się z publicznym podpisem GUI.
Nazwy zestawów nie trafiają do logów; prywatna mowa i zerowane bufory.

Runtime w tej sesji potwierdził6 pozycji, presets0/selected-1, stage0,
pełny scope z dwiema końcowymi kontrolami. Log ma jedynie rodzaj i długość
pól; native_calls0/private_payloads0. Niepuste zestawy sprawdzono fixtures,
nie tworzono próbnego zestawu użytkownika.

## Obsługa i granice

Tab/Shift+Tab przechodzą teraz przez cztery obszary: Zakładki, Reguły,
Ustawienia panelu, Powrót. Góra/Dół/Home/End wybierają; każda lista
zachowuje pozycję. Enter/Spacja reguły czyta opis. W Ustawieniach panelu
Enter/Spacja powtarza nazwę i stan; Lewa/Prawa również nie zmieniają gry.
Pozycje zestawów zawierają bieżące nazwy i wybrany/niewybrany.
Nie uruchamiamy resetu, zapisu, usuwania, wyboru zestawu ani Ironmana.
Nie otwieramy schowanego edytora nazwy. Pełne tooltipy tych kontrolek
i adapter Alt+T Zasad pozostają osobną pracą.

Odczyt jest niezależny od listy reguł: błąd dodatkowych pozycji nie usuwa
jej dokumentu. Po odmowie dodatkowego obszaru kolejny Tab przechodzi do
Powrotu; Escape nadal wraca. Krótkie BUSY używa wyłącznie pierwotnego
zamiaru300 ms, z pełnym state2/item/scope i sprawdzeniem terminu po read.
Pauza/fokus/źródło lub kolejny klawisz anulują/zastępują oczekiwanie.
Osobny INPUT_MODE_RULES12 dopuszcza Spację opisu bez rozszerzenia jej na
drzewo kraju; NVDA/modyfikatory/pauza i SI_INPUT_ACTIONS_ENABLED=0 zachowane.

## Sprawdzenia i artefakt

- Core Werror. Panel/parser39/39, kontroler883/883, aktor88/88,
  nawigacja822/822 PASS. Bez gry, NVDA i prywatnych danych w fixtures.
- Panel: pusty/niepusty model, wybrany podpis, niezgodność, duplikaty,
  zły indeks/limit/UTF8, parent/context/type/hidden, nieaktywna kontrolka
  odczytowa, pominięte ukryte pozycje, zmiana tekstu, brak częściowego wyniku.
- Kontroler: cztery obszary/pozycje, BUSY i pierwotny termin, świeży odczyt,
  brak native requestów dodatkowych pozycji, odrębny błąd/Tab do Powrotu,
  Escape i brak późnej akcji. Hook: Spacja/Shift+Tab i modyfikatory w nowym trybie.
- Niezmienione poprawki tooltipu: wcześniejsze engine519/natural_frame91 PASS.
- [DLL](../build/EU5AccessCore.rules-all-read-D0C4599087F3.dll):
  SHA256 D0C4599087F3CD7708C314A04BE1F89A931DA81BD74CAD74ADFCE848E3682C7B.
- [PDB](../build/EU5AccessCore.rules-all-read-D0C4599087F3.pdb):
  SHA256 C8240AEB3C70A5B18633355A592777B722AC85BD764C78EB7053D68F9BE04611.

Po instalacji najpierw dziecko tooltipu Alt+T → Tab → Enter raz.
Potem Zasady: reguły Historycznych, Enter opisu czarnej śmierci,
Tab do Ustawień panelu, Góra/Dół, Enter i Escape. Oczekujemy pełnych nazw,
wartości/opisów i odczytowego obszaru bez zmiany wartości. NVDA do oceny.

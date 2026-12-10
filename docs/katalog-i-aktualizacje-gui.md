# Katalog GUI i porównanie po aktualizacji EU5

Pierwszy katalog z 2 grudnia 2026 obejmuje lokalną instalację Steam
`26655995`, EXE SHA256 `5D52D6329A34D3978533BE7492882A807A92AA964E25D94E991B3233865C4BDE`.
Z 690 plików parser odczytał 687. Wskazał **340 kandydatów na samodzielne
okna** (46 w menu i 294 w grze), 3 nazwane panele osadzone, 584 inne
deklaracje główne do przejrzenia i 1073 deklaracje pomocnicze. Trzy
odmowy parsera są wypisane w katalogu. Są to deklaracje, na których można
oprzeć plan pomiarów. Powtórzone nazwy, warianty gry i DLC wciąż mogą
prowadzić do tej samej powierzchni. [Katalog do przeglądania](katalog-gui-26655995.md),
[katalog do porównań](../build/reports/gui-catalog-26655995-20261202.json).

Do 14 kandydatów przypięto raporty o wcześniejszych pracach, a tester
sprzętu ujęto osobno, bez kotwicy w pliku GUI. Na 326 kandydatach widnieje
„brak wpisu”. Oznacza to brak przypisanego dowodu w pierwszej wersji
rejestru. Manifest Core nadal wskazuje DB67, więc żadna historyczna próba
nie potwierdza obsługi na nowym EXE. [Rejestr dowodów](gui-coverage.json).

## Planowanie dostępności

1. Zacznij od sekcji menu lub gry w katalogu. Rozpoznaj wejście, powrót,
   panele osadzone i osobne dialogi na wybranej ścieżce.
2. Skorzystaj z już przypisanych dowodów oraz autorskich wskazówek do wejścia.
   Skróty z deklaracji w JSON należą do wnętrza danego drzewa. Powiązanie
   ich z otwarciem konkretnego okna wymaga pomiaru.
3. Dodaj do `gui-coverage.json` stabilny identyfikator, ścieżkę i
   jednoznaczną kotwicę z katalogu, raport oraz zakres dowodu dla otwarcia,
   odczytu, nawigacji, akcji i powrotu. Użyj dokładnego EXE i Core dla
   odbioru bieżącej obsługi. Starsze wpisy zachowaj jako historyczne.
4. Do pojedynczego okna zastosuj [procedurę deklaracji i próbek](metoda-kontraktow.md#od-deklaracji-gui-do-kontraktu-dll)
   oraz [Inspektor kontraktu](../tools/Inspect-EU5GuiContract.py). Katalog
   może wskazać deklaracje i możliwe zależności. Czytnik potrzebuje osobnego
   potwierdzenia, co rzeczywiście materializuje gra w danym stanie.
   Dla nieznanego jeszcze EXE podaj w inspektorze `--expect-exe-sha256`
   z pełnym odciskiem z katalogu, wyłącznie do porównania offline.
   [Przykład zastosowania na ekranach menu](weryfikacja-frontendu-5d52-20261202.md).

## Uruchomienie po patchu

Użyj Pythona 3.11 lub nowszego. Z katalogu projektu podaj rzeczywistą
ścieżkę instalacji i nowe nazwy
wyjściowe. Poniżej bazą są raporty z 2 grudnia. Następny przebieg może użyć
własnego poprzedniego katalogu i raportu aktualizacji.

```powershell
python -B tools/Inspect-EU5GuiCatalog.py `
  --game-root 'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V' `
  --access-manifest build/inprocess-install.json `
  --reference-catalog build/reports/gui-catalog-26655995-20261202.json `
  --reference-rtti build/reports/gui-update-26655995-20261202.json `
  --report build/reports/gui-catalog-nowy.json `
  --markdown docs/katalog-gui-nowy.md `
  --update-report build/reports/gui-update-nowy.json
```

Do samego spisu wystarczą `--game-root` i `--report`. `--markdown`
zapisuje listę dla człowieka. `--update-report` włącza ponowne
wyszukiwanie 16 dokładnych ról RTTI. `--reference-rtti` przyjmuje
samodzielny raport generatora lub zapis kandydatów z poprzedniego
raportu aktualizacji. Pierwszy przebieg bez poprzedniego katalogu oznacza
brak bazy porównania GUI.

Raport sprawdza aktualny EXE i sumy plików GUI. Porównuje pliki i
deklaracje oraz odciski zależności, także przechodnich odwołań do typów
i szablonów. Odcisk deklaracji pomija formatowanie i komentarze. Przy
kilku możliwych definicjach zapisuje niejednoznaczność i zachowuje ich
odciski. Przesuniętej lub przemianowanej kotwicy może odpowiadać para
„usunięto” i „dodano”. Zmiana w niezrozumianym pliku pozostaje
nierozstrzygnięta. To porównanie statycznych deklaracji i kandydatów
na ich zależności. Pełne rozwinięcie konkretnego wariantu wciąż należy
do inspektora profilu.

Ponowne ustalenie i sprawdzanie kandydatów zamiast ręcznego przepisywania
adresów pochodzi z [analizy CK3 Access](ck3-zgodnosc-aktualizacje-20261111.md).
W pierwszym przebiegu ponowne wyszukanie potwierdziło te same 16 dokładnych
typów i hierarchii co w DB67 oraz zmianę wszystkich 16 RVA głównych tablic
metod. Kolejka zawiera 15 znanych powierzchni do ponownego potwierdzenia,
w tym tester. Odczyt offsetów pól, ABI, aktywacja i jej wynik są odrębnymi
kontraktami. Zmiana EXE kieruje dany kontrakt do weryfikacji również przy
zgodnej deklaracji GUI. [Wynik aktualizacji](../build/reports/gui-update-26655995-20261202.json).

Sprawdzenia obejmują 8 testów katalogu i porównań oraz 4 istniejące testy
RTTI. Wykonano skan aktualnej instalacji i porównanie jej z zachowanym
profilem RTTI DB67. Ponowny skan aktualnej instalacji dał identyczny katalog
i 16 zgodnych RVA. W porównaniu cztery powtórzone kotwice i trzy odmowy
parsera nadal wymagają osobnego rozpoznania. Zwykła obsługa dostępności
nie wymaga tego narzędzia.
Nie ma nowej funkcji DLL do próby klawiaturą. Gra nie jest potrzebna do
tych sprawdzeń offline.

# Menu: usunięcie powielonego przechodzenia po łańcuchu

28 października2026. Dalszy etap po
[pomiarze kosztu542F/BE00](menu-koszt-odczytu-i-dalsze-adaptery-20261028.md).
Przygotowano kandydat93E3, który usuwa powielone przechodzenie po obiektach
w ponownym odczycie menu ID1–9. Zainstalowany i odebrany przez użytkownika
pozostaje BE00. Nie zmieniano klawiszy, otwierania, aktywacji ani powrotów.

## Zakres i dowód zachowania warunków

Zmiana dotyczy wyłącznie gałęzi prostych przycisków w `read_menu()` w
[eu5access_inprocess.c](../native/eu5access_inprocess.c). Nie zmieniono
odkrywania obiektów, wiązania, wspólnego czytnika podpisu, jego dwóch
snapshotów ani osobnej ścieżki Kontynuuj/ID0.

Starsza ścieżka odczytywała ponownie kandydata Textbox, szukała przycisku
wśród przodków i przechodziła `read_chain()`. Następnie
[public_caption_read](../native/public_button_caption.inc) jeszcze dwukrotnie
odczytywał typy, rodziców, członkostwo oraz kontekst tego samego łańcucha.
Usunięto ten wcześniejszy obchód; jego wynik pokrywają niezmienione snapshoty.

| Warunek BE00 | Pokrycie po zmianie |
| --- | --- |
| Zgodność adresów i rodzica przycisku z Found | Nadal świeży `read_candidate(button)` i porównanie rodzica. Binding wskazuje ten sam przycisk i Textbox co Found. |
| Zachowany łańcuch menu | Przed odczytem: depth3–32, zgodność głębokości i użytych elementów `caption.chain` z `menu.chain`, Textbox →przycisk, rodzic przycisku zgodny ze świeżym Candidate, ostatni element i właściciel równe panelowi. |
| Świeże typy, rodzice, członkostwo i kontekst | `public_caption_read()` porównuje zachowany binding z pierwszym snapshotem i drugim po odczytach tekstu. Nadal exact VT, +908, wzajemne członkostwo i kontekst. |
| Czytelność Textbox+D8 | Pozostawiono osobny odczyt4B; wspólny binder tego pola nie sprawdza. Wartość nie służy jako dowód widoczności. |
| Pierwsza nazwa mainmenu_panel | Nadal sprawdzana na zachowanych adresach: wcześniejszy element nie może mieć tej nazwy, ostatni musi ją mieć. Sam adres właściciela tego nie zastępuje. |
| Kotwice i kształt | Nazwane przyciski i anonimowa dolna grupa bez zmian; shape przed i po czytniku. Liczności Found nadal wymagane. |
| Kontynuuj i warunki ekranu | Osobna dotychczasowa gałąź ID0; bramki okien, rodziny Osiągnięć, korzeni, dialogów i FrontEnd bez zmian. |
| Publikacja i aktywacja | Cała tablica labels zerowana przed odczytem; commit tylko po sukcesie. `menu.chain/depths` pozostają dla MenuConfirmation. Żądania i walidacja na HWND bez zmian. |

Usunięcie wszystkich starych kontroli byłoby zmianą kontraktu: sam binder
nie zapewnia czytelności D8 i nie wyszukuje pierwszej nazwy panelu.
Dlatego te dwa warunki zachowano jawnie. Weryfikacja zgodności zachowanych
struktur jest lokalnym porównaniem; nie dodaje odczytów pamięci gry.

Nie twierdzimy, że odczyt jest atomowy lub że wykryje każde chwilowe
zaburzenie między instrukcjami. Zachowano końcową walidację i warunki
odmowy przy trwałej niespójności. Nie dodano cache tłumaczeń, pomijania
kontroli przy strzałce ani nowego wywołania gry. Ponieważ zmieniano własny
kod nad istniejącym kontraktem, nie była potrzebna nowa analiza ABI w Ghidrze.

## Sprawdzenia i artefakt

Dodano35 sprawdzeń nawigacji: rozbieżności Found/binding/obu łańcuchów,
głębokości0/33, obcy właściciel, Textbox, rodzic i kontekst, duplikat
liczności, wcześniejsza nazwa panelu, nieczytelne D8 Textbox/przycisku
oraz zmiana +908 lub rodzica podczas odczytu PdxString. Każda odmowa
sprawdza wyzerowanie całej tablicy podpisów, nie tylko bieżącej pozycji.
Istniejące testy zachowują zakres dodatkowych dzieci, tekstu, prywatności,
pozycji opcjonalnych i odmów zasłoniętego menu.

Jeden końcowy przebieg: **4294 PASS** — podpis43, nawigacja1509,
żądania aktywacji2014, konto83, źródło tooltipu ustawień645.
Core zbudowany z `-Wall -Wextra -Werror`.
[Manifest źródeł i wyników](../build/reports/public-captions-artifact-93E3E4C60BBD-20261028.json),
[archiwum kandydata](../build/EU5AccessCore.public-captions-93E3E4C60BBD.dll).
Pełny SHA256:93E3E4C60BBDB6F465C64D6F3664EC8857732F68C2D286519A1E2567F65EB9C1.

Przegląd kodu nie wykazał brakującego warunku względem BE00.
Testy są syntetyczne i nie zastępują próby nowej binarki w EU5/NVDA.
Zapisana kontrola manifestu i pliku instalacji nadal wskazuje BE00.

## Pomiar i stan dalszego kroku

[Wynik i utrwalone źródła](../build/diagnostics/menu-read-20261028-030823-8587282/result.json):
ten sam niezmieniony harness, kompilator i opcje dla542F, BE00 i93E3.
Siedem rund po50 operacji, z rotacją kolejności trzech wariantów;
84 próbki obejmują odczyt/wiązanie oraz naturalne inline/heap i wymuszone heap.
Każdy wariant sprawdza zgodne10 podpisów oraz odmowę zasłonięcia i obcego rodzica.
Wartości542F i BE00 poniżej pochodzą z tego wspólnego przebiegu, nie z
wcześniejszej sesji pomiarowej.

| Ponowny odczyt całego menu, naturalne inline/heap | Mediana | RPM | Bajty |
| --- | ---: | ---: | ---: |
| Stary542F | 0,192ms | 499 | 8998 |
| Zainstalowany BE00 | 0,552ms | 1428 | 15838 |
| Kandydat93E3 | 0,460ms | 1194 | 13814 |

Względem BE00: **16,7% mniej czasu**, **16,4% mniej odczytów**
i12,8% mniej bajtów w tym fixture. Zakres min/max czasu BE00:
0,538–0,590ms;93E3:0,444–0,464ms. Wszystkie liczniki były zgodne między
rundami. Wariant wymuszonego heap:0,563ms →0,478ms,1454 →1220 RPM.
Wiązanie z Found pozostało bez zmiany zakresu:1788 RPM/19182B w obu
nowych wersjach dla naturalnych ciągów; nie wnioskujemy o przyspieszeniu
wiązania z różnic czasu między tymi binarkami.

Kandydat nadal kosztuje więcej niż542F, który nie wykonuje wszystkich
dodatkowych kontroli podpisu. Nie wycinano dwóch snapshotów bindera ani
odczytów potwierdzających stabilność tekstu. Ten wynik uzasadnia usunięcie
wskazanego powielenia, nie kolejne pomijanie warunków lub masową migrację okien.

[Measure-EU5MenuRead.ps1](../tools/Measure-EU5MenuRead.ps1) przyjmuje teraz
opcjonalny `-CandidateReceipt` z manifestem budowy. Basowe źródła bierze
z utrwalonego wcześniejszego przebiegu, a kandydat musi odpowiadać własnemu
manifestowi. Zapisuje kopię harnessu i skryptu, hashe wszystkich transytywnych
include/binarek oraz surowe próbki. Poprawnie liczy także medianę parzystej
liczby rund. Składnia skryptu sprawdzona przed wykonaniem.

Ograniczenia takie jak w pierwszym pomiarze: własny proces i graf testowy,
root_snapshot=FALSE, bez globalnego discovery/FrontEnd, klawiatury,
aktywacji, EU5 i NVDA. Każdy wariant ma te same10 syntetycznych odmów RPM
na operację; są wliczone w liczby i nie stanowią odmowy całego odczytu.
Pierwszą kompilację benchmarku zablokował sandbox; identyczne polecenie
dokończono po zgodzie poza nim. Nie wykonywano dodatkowego udanego przebiegu.

Sprawdzenie możliwości usunięcia powtórzeń jest zakończone; kandydat został
zaimplementowany, zbudowany i zmierzony. **Nie jest zainstalowany** — plik
i manifest instalacji nadal wskazują BE00. Nie ma jeszcze pomiaru runtime
ani odbioru NVDA93E3 i nie deklarujemy szybszej reakcji klawisz →mowa.
Do zakończonych testów i benchmarku gra nie jest potrzebna.
Następny krok, jeżeli kandydat ma trafić do użycia: instalacja zgodnie
z istniejącą procedurą i krótka próba menu/Twórców. Udany odbiór BE00
pozostaje osobnym dowodem dla poprzedniej binarki.

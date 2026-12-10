# Pierwszy klawisz podczas aktualizacji Zasad — 18 października 2026

Użytkownik na D0C4 potwierdził odczyt reguł i dodatkowego panelu, lecz
strzałki, Tab i Enter często wymagały kilku naciśnięć. Rzeczywiste nazwy
zakładek to Ogólne, Gra Wieloosobowa i Dodatkowe; reguły Czarnej Śmierci
są w Dodatkowych. Wcześniejsze instrukcje „Historyczne” były błędne.
Wspólny Core1E9D zawiera poniższą poprawkę oraz
[utrzymanie rodzica podczas CHILD](tooltipy-kontrola-rodzica-podczas-dziecka-20261018.md).
Instalacja i następny krok wyłącznie w STATUS.

## Luka w przejęciu zamiaru

`mgr_ui_step` sprawdza stan okna przed wywołaniem `mre_ui_step`.
Przy zewnętrznym BUSY poprzednie `mre_ui_view_busy` pobierało klawisz
tylko przy uzbrojonym zamiarze zmiany. Zwykły pierwszy klawisz pozostawał
w kolejce bez `read_action`. Worker wybierał wtedy przerwę100 ms zamiast
10 ms używanych przez oczekujący odczyt. Kolejne BUSY mogły wyczerpać
pierwotne300 ms, zanim zamiar dotarł do istniejącego mechanizmu oczekiwania.
To potwierdzona luka w naszym kodzie, nie dowód jedynej przyczyny każdej
brakującej reakcji użytkownika.

[Kontroler](../native/map_rules_edit_controller.inc) odbiera teraz jeden
klawisz także przy pierwszym zewnętrznym BUSY. Klasyfikuje go przed
anulowaniem kierunku/potwierdzenia. Zachowuje wyłącznie czysty odczyt:
strzałki/Home/End/Tab oraz Enter/Spację opisu w Regułach lub panelu,
bez uzbrojonej zmiany. Zachowuje oryginalny tick, generation, stronę,
obszar i pozycję; nie mówi ani nie przesuwa pozycji podczas BUSY.

Powtórne BUSY bez nowego klawisza nie odnawia terminu. Nowy klawisz
zastępuje zamiar; nonpure usuwa go bez odroczenia akcji. Pending/awaiting
natywnej operacji usuwa oczekujący odczyt i nie zachowuje nowego przez ACK.
Zmiana fokusu, pauzy/generacji, źródła, pinów lub upływ300 ms anuluje
oczekiwanie. Świeże state2 i pełny czytnik pozycji nadal poprzedzają wynik;
termin jest sprawdzany również po czytaniu. Bramka przyjmowania klawiszy
nadal wygasa po300 ms i nie jest odnawiana na podstawie BUSY.

Zależności: K-INPUT, K-GUI, K-MODEL, K-READ, K-BUSY i K-SPEECH.
Zmieniono tylko kontroler Zasad i jego fixture; nie zmieniono wspólnego
scope, TTL, aktora, ABI ani klawiatury innych ekranów. Odbiorcy scope
z mapy kontraktów nie wymagają ponownego przebiegu. Brak nowej metody
gry: istniejące Ghidra/instrukcje modelu pozostają w raportach Zasad;
tej zmiany własnego kontrolera nie badano ponownie dekompilacją.

## Odczytowy pomiar obecnej sesji

[Raport](../build/reports/rules-read-timing-38748-134367496735580201-20261018.txt):
PID38748/creation134367496735580201, zgodny EXE i załadowany D0C4,
manifest i cztery pliki sprawdzone przed oraz po. Sonda RPM bez wejścia,
zapisu pamięci, getterów lub wywołań gry, do8 cykli/15 s.

Mierzy czyste odpowiedniki pełnych sekwencji state/item/panel, z tymi
samymi czytnikami modelu, powierzchni i dwoma końcowymi odczytami scope.
Lokalne piny zadania diagnostycznego nie potwierdzają rzeczywistego
ticketa kontrolera, fokusu ani pauzy; nie jest to pomiar działania hooka
lub dowód odsłuchu NVDA. Nie wypisuje treści ani nazw prywatnych zestawów.

| Droga | Udane / wykonane | Czas udanych odczytów |
| --- | --- | --- |
| Świeży pin | 5/8 | 5,456–6,990 ms |
| Stan okna | 4/5 | 3,419–3,749 ms |
| Pełna pozycja reguły | 3/5 | 4,977–5,214 ms |
| Pełny dodatkowy panel | 3/5 | 6,755–6,954 ms |

Pozostałe próby odmawiały z BUSY: aktualizacja wykryta podczas czytania
lub zmiana frame/update przy końcowej kontroli zależności. Panel miał6
pozycji i0 zestawów. Nie potrzeba wydłużać300 ms z powodu kosztu samego
odczytu. Krótka seria nie dowodzi stabilności pod innym obciążeniem.

[Pierwsze wejście](../build/reports/rules-first-enter-38748-20261018.txt)
odmówiło preparation_stage2/view_stage4, przed post_activation.
Stage4 obejmuje window/context/update8/frame/root i nie rozróżnia
dokładnej bramki. Następna próba miała dispatch7/63 ms; dispatch nie jest
ACK ani dowodem mowy. Nie przypisujemy tej odmowy do timeoutu300/500 ms
i nie ponawiamy automatycznie wejścia. `request_mgr_action` bez zmian.

## Sprawdzenia i wspólny artefakt

- Core Werror, [kontroler1127/1127](../build/reports/map_rules_edit_controller_selftest.20261018.1E9D2E7B4796.txt)
  i [nawigacja1002/1002](../build/reports/inprocess_navigation_selftest.20261018.1E9D2E7B4796.txt) PASS.
  Fixtures bez gry/NVDA. Przegląd niezależny bez uwag blokujących.
- Pierwsza strzałka/Tab/Enter opisu, dwa BUSY bez odnowienia ticka,
  dokładnie jeden świeży wynik, expiry300 oraz250+50 podczas read,
  fokus/pauza/generation/root, nowy klawisz/anulowanie i brak replay
  powrotu, zmiany lub zakładki. Pending→dispatch→ACK oraz awaiting→ACK
  nie zachowują zaległej strzałki.
- Niezmieniony transport tooltipów558/558 przeszedł w poprzednim710;
  nie ponawiano go po zmianie wyłącznie kontrolera Zasad.
- [DLL](../build/EU5AccessCore.tooltip-owner-rules-busy-1E9D2E7B4796.dll):
  SHA256 `1E9D2E7B47967331893BBFB09E0697194998E47E6D0084C53D141A0E13125062`.
- [PDB](../build/EU5AccessCore.tooltip-owner-rules-busy-1E9D2E7B4796.pdb):
  SHA256 `69953ED710451E931236CE30717CDF3368AE7266C5F2E49460C14CDC971631EA`.

## Klawisze i granice próby

Klawisze bez zmian: Tab/Shift+Tab między czterema obszarami,
Góra/Dół/Home/End wybór, Enter/Spacja reguły czyta opis. W Ustawieniach
panelu Enter powtarza nazwę i stan; opis Ironmana i Alt+T tego panelu
nadal nie są podłączone. Nie aktywować resetu/zapisu/zestawów ani Graj.

Po instalacji: najpierw dziecko „Prawosławie” przez lewy Alt+T → Tab →
Enter raz; potem osobno Escape. Następnie Zasady/Dodatkowe: kilka
pojedynczych strzałek i Tab, Enter opisu Czarnej Śmierci, odczyt panelu.
Oczekiwane bieżące nazwy/wartości/opisy reguł bez wielokrotnego naciskania
przy krótkim BUSY. Trwała odmowa i termin nadal mogą anulować klawisz.
Wygoda NVDA oraz treść/powrót dziecka wymagają rzeczywistej próby nowej DLL.

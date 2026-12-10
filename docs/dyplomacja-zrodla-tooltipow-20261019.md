# Dyplomacja kraju — źródła tooltipów, 19 października 2026

## Zakres dowodu

Użytkownik pozostawił otwartą Dyplomację wybranego kraju. Odczyty V45 i V45c
potwierdziły przed i po tę samą sesję start45/91C9, zgodny EXE1.0/C0DB,
manifest i cztery własne pliki oraz tożsamość załadowanej Core. Nie wysłano
wejścia ani nie wywołano getterów, formatterów lub metod gry. Nie odczytano
nazw, pól edycji ani treści tooltipów. Nie rozpoczęto kampanii.

- [V45 — kształt źródeł](../build/reports/country-diplomacy-source-45604-134368441771887268-91C9-20261019-v45-20261019-021130-4147886-f6ae26e6a501482fb9d8d7831d856354.txt):
  dwie spójne próbki z final2, 191 węzłów i 15 źródeł CUSTOM. Sam ten wynik
  nie dowodzi logicznego członkostwa modeli.
- [V45c — członkostwo modeli](../build/reports/country-diplomacy-member-45604-134368441771887268-91C9-20261019-v45c-20261019-023351-3561115-147c7180afa6464e88ab40fc0b8718b7.txt):
  dwie spójne próbki z final2, 15/15 źródeł ma jednoznaczne członkostwo
  i zgodny indeks. Jedna organizacja, trzy kategorie i 11 relacji (6/2/3).
  282ms, 32658 odczytów, 403404 bajty, bez odmowy budżetu lub odczytu Core.

Wcześniejszy V45b odmówił przed odczytem modeli, ponieważ nowa sonda miała
przesuniętą tablicę klas na znanej ścieżce GUI. V45c poprawił tę tablicę na
podstawie V45 i rozdzielił etapy diagnostyczne. Raporty i binaria V45b
zachowano; odmowa nie jest błędem DLL ani dowodem zmiany stanu gry.

To wynik jednej sesji i wybranego kraju. Nie potwierdza treści podpowiedzi,
ich zagnieżdżeń, ukrytego nadmiaru relacji ani wszystkich krajów i języków.

## Wspólne modele i warunki odczytu

Celowane odczyty Ghidry12.1.4 korzystały z istniejącego zgodnego projektu
w TEMP, bez pełnej autoanalizy, importowania kopii gry i zapisu projektu.
Ciała funkcji pozostały w TEMP. Metadane PE/Capstone osobno ustaliły dokładne
granice funkcji i używane pola. Parametry exact PE nie gwarantują rozmiaru
wcześniej istniejącego body Ghidry; istotne układy sprawdzono także pomiarem.

| Element | Wspólny model | Rekord źródła |
| --- | --- | --- |
| Kategoria relacji | GameLobby+90, wektor wskaźników | typ377 w tej sesji; tag3; descriptor75EF2C8; getter13BD5F0 |
| Relacja kategorii | RelationTypeItem+50, wektor wskaźników | typ686; tag3; descriptor75EF2B8; getter13BD510 |
| Organizacja | GameLobby+108 | typ64; tag2; descriptor75EF2D8; getter3B6B0C0 |

Typów nie wolno utrwalać jako samych liczb sesji. Odczyt wymaga bieżących,
różnych identyfikatorów z rozpoznanych globali oraz istniejącego typed
GameLobby/Country/provider/fullref i tej samej strony/locale.

RelationType i RelationDesc mają reprezentację inline record+8 albo
pośrednią przy lowbit deskryptora. Exact gettery6D i ich konwertery5B
rozpoznają te same deskryptory. Nasz kod odczytuje tylko wskazany skalar;
nie wykonuje getterów ani inicjalizatorów konwerterów.

Organizacja niesie pełny DWORD TPdxRef. Pasywne warunki resolvera9A2310
wiążą go z jednym slotem typowanej bazy oraz pełnym object+130. V45c porównał
ten obiekt z dokładnie jednym elementem GameLobby+108. Stride8 tego wektora
był jawnie oznaczoną hipotezą wspólnego collection descriptor624A2E0;
niezależne porównanie referencji, slotu i wskaźnika potwierdziło go w próbce.
Country.GetInternationalOrganizations przebudowuje globalny scratch i nie
jest źródłem cache wybranego kraju. Nie wywołujemy go ani nie korzystamy
z tego scratch jako źródła naszej nawigacji.

Nagłówek kategorii odziedziczył model po czterech węzłach. Rozwiązanie
rekordu wymaga zgodnej drogi native31427D0: pierwszy właściwy supplied
record, source/supply+F8 przed fizycznym parent+F0, brak duplikatu i cyklu.
Obcy redirect, nieznana reprezentacja lub utracony member odmawia.
Sama kolejność dzieci i etykieta pozycyjna nie są dowodem modelu.

## Źródło GUI i wspólny silnik

Nagłówki mają VT6315CE8, a relacje i organizacja VT656D6E8. Są to
kontenery z własnym CUSTOM, nie same IMAGE. Pełne PE/RTTI wyklucza
PushButton dla obu klas; [osobny kontrakt noAction](tooltipy-zrodla-kontenery-20261019.md)
opisuje fabrykę, źródło Extra i zachowany exact VT. Prefab nadal musi mieć
potwierdzony brak AnyAction; pozostałe guardy silnika pozostają.

Przygotowywana pozycja nawigacji ma jawny rodzaj właściciela tooltipu.
Nie wolno kierować kontenera do czytnika TEXT/3C8 ani tworzyć dla niego
pozornego podpisu tekstowego. Każde użycie wymaga świeżej ścieżki, klasy,
definition/plain, typowanego rekordu i członkostwa modelu. Kopia dla panelu
podpowiedzi zachowuje własny proof, bez wskaźników do roboczej pamięci UI.

Etykiety „Kategoria relacji N”, „Relacja N w kategorii M” i „Organizacja
międzynarodowa N” opisują lokalną pozycję. Nie udają nazw z gry ani treści
tooltipów. Alt+T korzysta z istniejącego panelu dwóch list; Enter na źródle
nie aktywuje relacji lub organizacji. Brak potwierdzenia daje odmowę,
bez automatycznego ponowienia i bez zamiany nieznanych danych na pustą listę.

## Stan implementacji

Źródła i integracja są w [DLL6C7C](../build/reports/preset-diplomacy-access-artifact-6C7C72DBEB34-20261019.md):
Core Werror/model540/panel364/workspace1177/boundary627/read271/navigation1253
PASS, razem z Zestawami i silnikiem6708 PASS. Rzeczywiste fixtures obejmują
IO, kategorię i relację, duplikaty w niezmienionych nagłówkach wektorów,
zmiany referencji/rekordów/rodzica oraz final1/final2. Boundary fixture
wykrywa próbę czytania kontenera jako TEXT i sprawdza własną frozen copy/memo.
6C7C zainstalowana w start47. Najwyższy [STATUS](../STATUS.md) podaje kolejny krok.
Pomiary i fixtures nie stanowią próby odczytu body lub oceny NVDA.

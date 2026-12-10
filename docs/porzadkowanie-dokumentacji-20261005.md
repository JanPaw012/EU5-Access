# Porządkowanie dokumentacji — 5 października 2026

Etap wykonany na polecenie użytkownika: uporządkować dokumentację,
usunąć zbędne dane i stworzyć indeks API. Zakres obejmuje dokumenty;
nie zmieniono własnego kodu, DLL, instalacji ani konfiguracji EU5.

## Zmiany

- AGENTS: trwałe reguły pracy zamiast historii kolejnych prób. Szczegółowe uzgodnienia klawiatury przeniesiono do osobnego dokumentu wymaganego przed zmianą interfejsu.
- README: aktualna architektura i zakres, usunięty dawny opis etapu bez strzałek i Entera.
- STATUS: ostatnia instalacja, zakres potwierdzeń, ograniczenia i jeden następny krok; bez powielania całej historii.
- Przekazanie: krótka kolejność czytania, zasady zgód i granice obecnej funkcji.
- [Indeks API](api-index.md): mechanizmy GUI, tekst, wejście, mowa, modele okien, akcje i potwierdzenia wyników. Wskazuje kod, pochodzenie pomiarów i ograniczenia; obejmuje menu, konto, Ustawienia i mapę.
- [Uzgodnienia](uzgodnienia-obslugi.md): zachowane klawisze, wyjątki Escape, terminy drugiego Entera, prywatność i kwarantanna sterowania.
- [Katalog](README.md): raporty tematyczne i wcześniejsze prototypy. Dawne raporty pozostają pod swoimi ścieżkami, aby nie zerwać odnośników do dowodów.

Usunięto powtarzaną historię z aktywnych punktów wejścia, stare plany
i nieaktualne opisy funkcji. Nie usuwano dowodów pomiarów ani kopii DLL
potrzebnych do diagnozy i wycofania. Pełny poprzedni STATUS znajduje się
w [archiwum](archiwum/status-do-20261005.md), z ostrzeżeniem o historycznym
znaczeniu określeń „bieżący”, poleceń, PID i hashów.

## Kopie i odtwarzanie

Przed zmianą czterech istniejących dokumentów zachowano ich dokładne bajty
oraz sprawdzono SHA256. Kopie:
[build/documentation-backups/20261005-030640-968](../build/documentation-backups/20261005-030640-968/).
[Manifest](../build/documentation-backups/20261005-030640-968/manifest.json)
wskazuje oryginalną ścieżkę, plik kopii, liczbę bajtów i hash.
Kopia przekazania nazywa się docs__przekazanie-nowy-czat.md.

Archiwum STATUS zachowuje treść historyczną; zmieniono tylko względne
odnośniki plikowe z uwagi na głębszy katalog i dodano ostrzeżenie.
Ścieżki zapisane w kodzie lub jako zwykły tekst odnoszą się nadal do
workspace z czasu raportu. Oryginalny plik jest także w kopii bajtowej.

## Sprawdzenie dokumentów

Sprawdzono ścieżki i kotwice 441 lokalnych odnośników w ośmiu aktywnych
dokumentach oraz archiwum. Poprawiono względny link do licencji w archiwum.
Wszystkie odnośniki prowadzą do istniejących plików/katalogów i wskazanych
nagłówków. Katalog obejmuje wszystkie raporty Markdown bezpośrednio w docs.
29 nazw własnych funkcji wymienionych w indeksie znaleziono w kodzie native;
to weryfikacja referencji, nie sprawdzenie działania ani ABI. Kopie czterech
oryginałów mają zgodne hashe i rozmiary.
[Zapis sprawdzenia](../build/reports/documentation-audit-20261005.json).

Sprawdzono zachowanie krytycznych uzgodnień: każdorazowa zgoda na start,
zamknięta gra i wycofanie przy wymianie DLL, własna nawigacja, brak OCR
i stałego pomocnika, prywatne dane konta, tylko OK dokumentów, terminy
potwierdzeń, wyłączone operacje sterowania i zakres potwierdzeń NVDA.

Cztery aktywne punkty wejścia skrócono łącznie z 488 255 do około
17 300 bajtów (o około 96,5%). Wydzielony indeks i uzgodnienia czyta się
według zadania, a historię wyłącznie w razie potrzeby.

| Dokument | Przed porządkowaniem | Po porządkowaniu |
| --- | ---: | ---: |
| AGENTS | 43 422 B | około 7,6 kB |
| STATUS | 334 613 B | około 5,3 kB |
| README projektu | 11 595 B | około 2,7 kB |
| Przekazanie | 98 625 B | około 1,6 kB |

Nie uruchamiano kompilacji, testów kodu/gry, sond, Ghidry ani EU5.
Indeks korzysta z własnego kodu i istniejących raportów; nie przedstawia
ich jako nowych pomiarów ani oficjalnego API. Nie ma nowej funkcji do
próby z NVDA. Nie importowano kodu lub instrukcji zewnętrznego szablonu.

## Następny krok

Przy kolejnym zleceniu wybrać odpowiedni wpis indeksu API, przeczytać
jego źródła oraz uzgodnienia i przygotować jedną sprawdzalną zmianę.
Obsługa EN i zewnętrzny kanał diagnostyczny asystenta pozostają planami.

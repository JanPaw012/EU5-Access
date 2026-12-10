# Wybór kraju i Zasady przy pustym wyborze — 18 października 2026

Na EFE6 użytkownik usłyszał odmowę potwierdzenia żądania wyboru kraju.
Otwarcie Zasad także odmówiło: log wskazał request_stage2 oraz view_stage4
i 14, bez postu. Stage2 obejmuje widok i `mgr_selection`; view14 oznacza OK.
Próbę tooltipu opisu kraju odłożono, ponieważ nie udało się wybrać kraju.
Nie ponawiano akcji ani nie rozpoczynano kampanii.

## Odczytowy pomiar V3

[Raport RPM V3](../build/reports/lobby-selection-rules-proof-42536-134368159116270358-EFE6-20261018-v3.txt)
sprawdził dokładną sesję, EXE C0DB, manifest i cztery pliki instalacji oraz
załadowany Core EFE6 przed i po pomiarze. Pełne źródło 1714 krajów oraz locale
przeszły RDS final2. Nie odczytywano nazw ani prywatnych danych.

Dwie z trzech rund były spójne po obu końcowych kontrolach zależności.
Rundę 1 odrzucono: reason6, kontrola 1, zmieniona zależność. Jej wartości
nie stanowią dowodu. W obu przyjętych rundach:

- MapDocument i źródło były bieżące; strict List=0, READ List=1 oraz
  rozpoznany naturalny popup wiersza=1.
- Bieżący tuple był dokładnie pusty: provider=0 i fullref=FFFFFFFF.
  SP=1, `mgr_selection`=0. Czytnik w mierzonej EFE6 wymagał niepustego Country.
- Widok Zasad był CLOSED, view_stage14, bez BUSY. Binder otwarcia=1,
  fizyczny nagłówek przycisku=1, disabled bit2 równy 0.
- Dla native indeksów 0, 1, count−1: exact member, `mpcs_identity`,
  `mpcs_selection_read` i `mpcs_before_valid` dały 1. To trzech reprezentantów
  w każdej z dwóch przyjętych rund; pusty tuple jest poprawnym stanem before.

Cała sonda trwała 172 ms: 27285 odczytów, 319855 B. To koszt metadanych sondy,
nie latencja interfejsu lub NVDA. Nie wywołano predykatu ani selekcji kraju,
native Mode, getterów, zdarzeń, wejścia klawiatury lub zapisu do gry.

Reprezentanci nie są dowodem indeksu podświetlonego wcześniej przez użytkownika.
V3 nie odtwarza historycznego TTL, fokusu, modyfikatorów ani pełnego requestu.
Nie potwierdza wywołania modelu, natywnej aktywacji, ACK lub odsłuchu NVDA.
Wskazuje dwie bieżące granice: różnicę strict/READ przy znanym popupie oraz
niepusty pin wymagany przez Rules mimo poprawnego pustego wyboru.

## Ustalenia Ghidry i przygotowywane warianty

Root zakończył celowaną Ghidrę zgodnego EXE: 3136970:14B oraz 323D580:5F1;
ABI sprawdzają też [niezależne instrukcje](../build/reports/settings-tooltip-clear-instructions-20261007.txt).
Raport `lobby-selection-tooltip-clear-20261018.txt` i surowe ciała pozostają w TEMP.
Clear jest void(context), usuwa cały stos kandydatów; aktualizacja następnej
klatki może ponownie dodać podpowiedź. Funkcji nie wywoływano w tej próbie.
Samo Clear nie potwierdza dopuszczalności ani sukcesu wyboru kraju.

Rules ma już zaimplementowany pin dokładnie pustego tuple 0/FFFFFFFF,
z country=0; mieszane pary odmawiają. Pin musi pozostać identyczny w handlerze,
ACK i zamknięciu. Osobny `mp_rules_open_pick_surface_ready_extra` dotyczy tylko
otwarcia CLOSED i znanego popupu wiersza. Nadal wymagane pełne NativePick
special0/rootexact, blocked/mode, świeżość, repeat i zdarzenie12/13 na HWND.
Odczyt, edycja, OPEN ACK i zamknięcie nie dziedziczą tego wyjątku.

Osobny CountrySelect jest zaimplementowany. Przygotowanie wymaga dokładnie
jednego typowanego popupu wiersza oraz pinu jego źródła/cache/redirect i ścieżki.
Pełny tuple jego Country musi występować dokładnie raz w zachowanym źródle;
następnie wymagany świeży exact member. Fizyczny wiersz sam tego nie dowodzi.
Worker zachowuje niezmienny pin i wymaga braku aktywnego panelu, oczekującego
odczytu oraz publikacji tooltipu. Nie odczytuje ledgerów należących do HWND;
te sprawdza osobno aktor. Przygotowanie nie upoważnia jeszcze do selekcji.

Na HWND wymagane są wszystkie bramki transportów, quarantine i ledger idle,
oraz wykonywanie tego samego requestu. Guarded native Clear3136970 jest
void(context), wywoływane dokładnie raz. Potem cały strict proof celu i before
powstaje od nowa, w pierwotnym deadline, bez odnowienia terminu. Stary widget
nie jest dereferencjonowany po Clear. Brak replay selekcji i ACK z samego Clear;
sukces nadal wymaga świeżego dokładnego wybranego Country w modelu.
Wyjątek samego Clear trwale blokuje zwykłą aktywację i natywne tooltipy
przez istniejące flagi, bez resetowania właścicieli lub cleanup. Późniejsza
odmowa strict albo błąd predykatu/selekcji nie uruchamia tego nowego seam.

Gotowy, niezainstalowany A42E zawiera tylko wcześniejszą poprawkę Sort
i mowę 72E8; nie jest poprawką CountrySelect ani pustego pinu Rules.
Nowe warianty są zbudowane we wspólnym
[AEFF853F24E0](../build/reports/lobby-selection-rules-artifact-AEFF853F24E0-20261018.md).
Core Werror, rzeczywisty surface/pin728, Select254, actual-Core nawigacja
i guard1208, Rules activation174 i readscope64 przeszły. Niezależny review
potwierdził domknięcie blokady po błędzie Clear. Testy stosują własną pamięć
i jawne substytuty wywołań native; nie są próbą w grze.
Użytkownik potwierdził wybór kraju z Listy na AEFF i zmniejszenie liczby
ostrzeżeń mapy do jednego po pojawieniu się przycisków. To próba NVDA;
nowy log18:12:14Z tej samej sesji37 potwierdził dwa Select z
prepared1/started1/clear1/dispatched1/confirmed1, result13 i125ms.
To runtime Clear, ponownego strict proof i świeżego ACK selekcji; nie jest
odrębnym dowodem natywnego pickera/eventu dla Sort lub Rules.
Stan instalacji i prób, pełne hashe oraz start prowadzi [STATUS](../STATUS.md).
Alt+T na Podsumowaniu Anglii pozostał bez odpowiedzi; [diagnoza oferty](tooltipy-brak-oferty-20261018.md)
potwierdziła pozostawioną widoczną Listę z rozpoznanym popupem wiersza,
strict0/READ1 i wolny binding. Odczyt Zasad oraz opis użytkownik potwierdził;
zmiana wariantu nie doszła do potwierdzenia.
Udanej selekcji nie powtarzać. Odmowa nie daje
automatycznego ponowienia; samo Clear nie jest sukcesem wyboru kraju.

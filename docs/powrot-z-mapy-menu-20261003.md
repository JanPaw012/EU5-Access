# Powrót dostępnego menu z mapy — 3 października 2026

Użytkownik zgłosił po Wstecz z nieobsługiwanej listy powrót widocznego menu,
ale brak jego nawigacji. Polecił naprawić to przed instalacją przygotowanego
drzewa krajów. W zainstalowanej Core525 nie zmieniano kodu podczas próby.

## Obserwacja i źródła

PID4688, creation134355283315338021. Własny log odnotował MAP_BACK/token4
na HWND33300 o20:45:18.787UTC, wiek63ms/result7, potem frontend_returned.
Odkrywanie menu jednak odrzucało dwa obiekty Osiągnięć i uruchamiało kolejne
szerokie skany bez wyniku. To nie awaria NVDA ani sam brak fokusu.

Ograniczona sonda `native/map_frontend_probe.c`, z ponowną kontrolą dokładnego
EXE C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF,
potwierdziła jeden stabilny root/context oraz dwa różne achievements_window
pod tym samym windows_layer. Oba miały znany stan zamknięty24018; Settings4018.
Raport przed poprawką: `build/reports/map-frontend-return-4688-20261003.txt`.
To nowy pomiar żywej pamięci, nie nowa dekompilacja. Wykorzystano wcześniej
ustalone kontrakty typed frontend oraz 20-bitowych flag.

## Zmiana

Jednokontekstowe menu wymaga niezależnej typed frontend identity (trzy typowane
obiekty, dwie stabilne próbki), przed i po odkrywaniu oraz każdorazowo przy
użyciu zachowanego Menu. Zwykła polityka częściowego startup nadal odmawia
menu z jednym root. Wszystkie sloty, tool-dialogi, wzajemne podłączenia,
pełne podpisy menu i wcześniejsze bramki okien pozostają.

Rodzina Osiągnięć dopuszcza najwyżej32 unikalne obiekty przy wspólnej warstwie.
Odczyt aktualnej listy rodzeństwa wymaga tego samego pełnego zestawu tożsamości.
Menu wymaga wszystkich zamkniętych24018; inny stan blokuje, utrata zestawu
unieważnia snapshot. Odczyt/akcja Osiągnięć wybiera tylko jedyny widoczny24000,
gdy pozostałe są potwierdzone zamknięte. Nieznany stan, dwa widoczne lub
duplikat odmawiają niezależnie od kolejności. ACK zamknięcia potwierdza
rzeczywisty żądany obiekt rodziny, nie jej pierwszy reprezentant.

## Sprawdzenie

Końcowy Core F88D247ACA108F17DA62A7C3ACCD6C03D1F1E7AE540F13706098A088C8AB8706
oraz obie sondy z Werror. GUI roots22/navigation583/Achievements81 =686 PASS.
Fixtures obejmują retained hidden sibling, jeden/dwa widoczne, obie kolejności
nieznany/widoczny, niepełny zestaw, duplikat i ACK drugiego zamkniętego obiektu.
Przegląd statyczny wskazał dodatkowe użycia reprezentanta w workerze/ACK;
zostały poprawione przed końcowym przebiegiem. Początkowy build przerwał
nieużywany wrapper; zachowano jego użycie zamiast wyłączać Werror.

`build/reports/map-frontend-fixed-4688-20261003.txt`: nowy produkcyjny czytnik
na tym samym stanie potwierdził roots1, frontend1, menu_count10, family2,
root_match1 i CONTEXT_MENU; końcowy snapshot stabilny. Nativecalls0/heapscan0,
bez eksportu treści podpisów lub payloadów konta. Sonda nie aktywuje gry.
Nie jest to jeszcze potwierdzenie NVDA ani powrotu po każdym rodzaju modalu.

Instalacja i próba wspólne z drzewem; bieżący stan w najwyższym STATUS.

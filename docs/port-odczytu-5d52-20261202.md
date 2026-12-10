# Port odczytu frontendu EU5 na 5D52

2 grudnia 2026. **Core CCDC9393CD18 jest zainstalowany** dla EU5 1.4.9,
Steam build 26655995, EXE 5D52. W tej fazie przywrócono odczyt testera
sprzętu, dziewięciu publicznych pozycji menu i pełnego dokumentu Twórców.
Enter i Escape przekazywane są grze. Natywne akcje dostępności, dodatkowe
odczyty menu (w tym Kontynuuj, konto, wersja, suma i Mody/DLC) oraz polecenia
diagnozy MCP na 5D52 czekają na osobny port.
[Dowód instalacji](../build/reports/core-5d52-read-install-20261202.json).

## Podstawa odczytu

Pomiary wykorzystują wcześniej wyznaczone RTTI i świadek pola Textbox
`+3C0`. Celowane instrukcje wskazały manager kontekstów `FBD87D0` i
rejestr `FBD87E8`, rekord o rozmiarze `10h`, z wskaźnikiem pod `+0`
i zajętością pod `+8`. Nowe położenie opiera się na łańcuchu
`5AF4400 → 5AF4420 → 5B37CE0 → 5B37EC0` i sprawdzeniu granicy 16.
Instrukcje i źródła RTTI pozostały rozdzielone od dowodów stanu w grze.
[Instrukcje](../build/reports/compat-5d52-registry-witnesses-20261202.json),
[typy Icon i ScrollBar](../build/reports/compat-5d52-frontend-read-types-20261202.json).

Sonda metadanych przeszła 96 kontroli. Świeża sesja 5D52 z Core2307
przeszła bramkę sondy, a Core2307 nadal odmawiał własnego uruchomienia.
Sonda obserwowała dwa korzenie, dziesięć pozycji GUI z wyłączonym
payloadem Kontynuuj oraz właściwy zewnętrzny i wewnętrzny Wstecz.
Pierwszy odczyt przed utworzeniem menu odrzucono.
[Pomiary metadanych](../build/reports/compat-5d52-runtime-menu-20261202-192119-5261046.json).

Sonda rzeczywistych czytników 542F/DB67, z adresami 5D52, potwierdziła w
tej sesji kolejno:

- Dokładny szablon i trzy publiczne pola aktywnego testera. Menu odmówiło
  podczas modalu. [Wynik testera](../build/compat-5d52-reader/20261202-192453-2167003.json).
- Dziewięć bieżących podpisów po zwykłym zamknięciu testera.
  [Wynik menu](../build/reports/compat-5d52-reader-open-menu-20261202.json).
- Dwie pokazane powierzchnie Twórców, źródło dokumentu, Wstecz i 2312
  wierszy. [Wynik otwartego okna](../build/reports/compat-5d52-reader-credits-open-20261202-192639-1952443.json).
- Dwie ukryte powierzchnie, niedostępny dokument i powrót odczytu menu.
  [Wynik po powrocie](../build/reports/compat-5d52-reader-returned-menu-20261202-192723-7796350.json).

Otwieranie i zamykanie paneli w pierwszej sesji wykonywano zwykłymi
kliknięciami przez Computer Use. Ten wynik potwierdza przejścia GUI
i odczyt sondą. Kontrakt natywnego zdarzenia Core nadal wymaga pomiaru.
Sondy nie publikują payloadów ani danych prywatnych.

## Zainstalowany wariant

[Oddzielna jednostka kompilacji](../native/core_5d52_read_stage.c) weryfikuje
SHA256 i nagłówki PE. Ładuje klienta NVDA i obsługuje cztery klawisze odczytu
po potwierdzeniu bieżącej powierzchni oraz fokusu gry. Kontrole 542F
działają na nowej tożsamości typów i sprawdzonych polach. Żądania aktywacji
i mostek MCP zostały poza tym wariantem.

[Budowa](../build/reports/core-5d52-read-build-20261202.json) przeszła 29
kontroli z `-Werror`. Sprawdzono używany przez DLL filtr klawiszy, nawigację,
odmowę obcego identyfikatora oraz bramkę EXE na własnym procesie. Audyt
definicji w pośrednim kodzie sprawdził brak aktorów, mostka i dawnych
odbiorników, a link wykorzystał dokładnie sprawdzony plik. Instalator
zweryfikował zamkniętą grę, EXE i wszystkie cztery własne pliki, zweryfikował
kopię poprzedniego Core oraz sprawdził hashe po wymianie.

Osobny zatwierdzony [start nowego Core](../build/reports/core-5d52-read-start-20261202-02.json)
potwierdził obecność CCDC i klienta NVDA w 5D52. Użytkownik potwierdził
odczyt testera. Odsłuch menu i Twórców w zainstalowanym wariancie pozostaje
do próby. Po potwierdzeniu testera Computer Use dwukrotnie zwróciło
`failed to activate captured window`; przerwano zdalne wejście.

Góra/Dół i Home/End czytają pozycje bieżącej powierzchni. Na testerze End
wybiera odczyt „OK”. W Twórcach Home czyta początek, a End odczytuje
pozycję „Wstecz”. Ctrl+Shift+F12 nadal przełącza pauzę. Enter i Escape
działają zgodnie z bieżącą obsługą samej gry. Następny krok to osobny
pomiar akcji OK testera na 5D52 przed przeniesieniem pozostałych aktorów.
Gra nie jest już potrzebna do zakończonych pomiarów odczytu.

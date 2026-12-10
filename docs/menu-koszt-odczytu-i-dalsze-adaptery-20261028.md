# Koszt odczytu menu i zakres dalszego wykorzystania

28 października2026. Nowy wspólny czytnik podpisu jest narzędziem
wiarygodnego wiązania tekstu z przyciskiem. Pomiar poniżej **nie potwierdził
przyspieszenia odczytu menu**. Procedura GUI i wspólne narzędzia offline
nadają się do kolejnych okien, ale oszczędność czasu ich przygotowania
pozostaje niezmierzona.

Wdrożenie i odbiór BE00 opisuje
[raport podpisów](podpisy-przyciskow-wdrozenie-20261024.md).
W tym etapie nie zmieniano źródeł produkcyjnych ani zainstalowanej DLL.
Nie uruchamiano EU5, nie odczytywano jej pamięci i nie wykonywano akcji.
Późniejsze [usunięcie powielonej walidacji w kandydacie93E3](menu-usuniecie-powtorzen-20261028.md)
ma osobny dowód zachowania warunków, testy i wspólne porównanie trzech wersji.

## Co zmierzono

[Measure-EU5MenuRead.ps1](../tools/Measure-EU5MenuRead.ps1) buduje dwa
warianty tego samego [harnessu](../tools/benchmarks/menu_read_benchmark.c).
Źródła starego542F pochodzą z własnej kopii sprzed zmiany i plików zgodnych
z manifestem bazowej sondy. Bieżący BE00 jest przypięty manifestem budowy.
Przed kompilacją sprawdzane są hashe wszystkich transytywnych include:
188 starych i189 bieżących, bez arbitralnego podstawiania nowszych plików.
Hashe źródeł wejściowych i narzędzia ponownie sprawdzono po przebiegu.

W obu wariantach wywołano produkcyjne `build_menu_from_found()` i
`read_menu()` na identycznym grafie dziesięciu publicznych pozycji PL.
Graf jest oparty na istniejącym fixture nawigacji. `ReadProcessMemory`
czyta rzeczywistą pamięć własnego procesu; wrapper tylko zlicza wywołania,
bajty i odmowy. Nie zastępuje ich szybszym memcpy.

Zig0.14.1, te same opcje `-O2 -Wall -Wextra -Werror`. Siedem rund
z naprzemienną kolejnością wariantów,50 operacji w próbce,5 rozgrzewających.
Czas mierzony QueryPerformanceCounter; tabela podaje mediany rund.
Każdy wariant sprawdza ten sam komplet10 podpisów i odmowę zasłoniętego menu
oraz obcego rodzica. Obie reprezentacje ciągu przechodzą te kontrole.

[Pełny wynik i hashe](../build/diagnostics/menu-read-20261028-023904-5420025/result.json)
zachowują56 próbek, zakresy min/max, binarki i źródła. Syntetyczny graf
powoduje10 odmów RPM na operację w obu wersjach; są wliczone w koszt,
nie pominięte. Cała operacja kończy się poprawnym wynikiem.

## Wynik

Naturalny wariant PdxString: krótkie podpisy inline, dłuższe heap.
Wiązanie obejmuje reset kopii kontekstu; wejściowy zestaw Found jest już
odkryty i jednakowy. Nie jest to pomiar całego odkrywania drzewa.

| Operacja | 542F | BE00 | Odczyty RPM:542F → BE00 | Bajty:542F → BE00 |
| --- | ---: | ---: | ---: | ---: |
| `read_menu()` | 0,186ms | 0,540ms | 499 →1428 | 8998 →15838 |
| Wiązanie z Found | 0,120ms | 0,679ms | 321 →1788 | 5720 →19182 |

Przy wymuszeniu heap dla wszystkich podpisów odczyt wyniósł0,195ms →0,556ms,
a wiązanie0,136ms →0,693ms. Wniosek pozostaje ten sam.
W naturalnym wariancie odczyt jest około2,9 razy droższy czasowo,
o około0,354ms na całe dziesięć pozycji w tym fixture.

To porównanie dwóch różnych zakresów dowodu: BE00 dodatkowo sprawdza +908,
kontekst, kształt poddrzewa, stabilny PdxString i ponownie tożsamość podpisu.
W badanym BE00 zachowano także starszą kontrolę kandydatów i łańcucha,
więc część danych strukturalnych jest odczytywana wielokrotnie. Analiza kodu
wyjaśnia kierunek wzrostu kosztu; benchmark nie przypisuje osobno czasu
każdemu sprawdzeniu. Nie usuwać zabezpieczeń dla poprawienia liczby.

**Granica pomiaru:** root_snapshot=FALSE, bez globalnej tablicy korzeni,
FrontEnd identity, pełnego odkrywania GUI, wątku nawigacji, harmonogramu gry,
aktywacji i mowy. Wynik nie jest czasem klawisz → NVDA ani bezpośrednim
profilem zainstalowanej DLL w EU5. Do takiego pomiaru potrzebna byłaby
osobna ograniczona instrumentacja. Nie ma podstaw do obietnicy szybszej
reakcji gry ani do uznania wzrostu0,354ms za odczuwalną regresję NVDA.

## Co można przenieść do istniejących okien

To wstępny przegląd kodu odbiorców, nie potwierdzenie kolejnych adapterów.
Wspólny czytnik obsługuje krótki podpis konkretnego przycisku, do63 jednostek
UTF-16. Nie zastępuje czytników dokumentów, katalogów, formularzy i modeli.
Poza menu/Twórcami nie wykazano tu, że +908 wskazuje dotychczasowy podpis
we wszystkich stanach okna. Sam jednakowy VT przycisku nie wystarcza.

| Okno/rodzina | Istniejący kształt i dalsze działanie |
| --- | --- |
| [Wczytaj grę](../native/load_game_content.inc) | Wstecz ma jeden bezpośredni Textbox. Najbliższy kandydat do wariantu menu; zmierzyć +908, kontekst i otwarte/zamknięte okno. Lista zapisów pozostaje osobnym modelem. |
| [Nowa gra](../native/new_game_content.inc) | Dowolny kraj, polecane kraje i zamknięcie mają pojedynczy Textbox; Pomiń ma podpis jako rodzeństwo i pusty przycisk. Ta ostatnia pozycja wymaga osobnego wariantu. |
| [Polecane kraje](../native/new_game_recommended_content.inc) | Graj ma prosty podpis, Wstecz/Dowolny inne dzieci, Pomiń tekst obok. Nie przenosić jednego kształtu na całą rodzinę. |
| [Ustawienia](../native/settings_content.inc) | Dwa przyciski stopki mają po dwoje dzieci; potrzebny wariant publicznego podpisu z dodatkowym dzieckiem, odrębny od wewnętrznego back_button Twórców. Kontrolki wartości i kategorie pozostają osobne. |
| [Tester](../native/eu5access_inprocess.c) | OK jest kandydatem; zachować istniejące powiązanie języka tytułu i komunikatu oraz oddzielny kontrakt aktywacji. Brakuje pomiaru +908. |
| [Osiągnięcia](../native/achievements_content.inc) | Teksty filtrów są pod dodatkowym kontenerem. Obecny bezpośredni wariant nie obejmuje tego kształtu; grupy i wiersze nadal pochodzą z modelu. |
| [Logowanie](../native/login_content.inc), [tworzenie konta](../native/create_account_content.inc), [profil](../native/social_profile_content.inc) | Mieszane przyciski z jednym/dwoma dziećmi. Mierzyć wyłącznie publiczne podpisy i zachować bramki modelu, potwierdzenia oraz prywatną obsługę edytorów. |
| [Dokument prawny](../native/legal_document_content.inc), [komunikat konta](../native/account_message_content.inc), [ostrzeżenie zestawu](../native/dlc_warning_content.inc) | Publiczne OK/Anuluj są kandydatami do osobnych profili; tekst dokumentu i typowana notification pozostają odrębne. |
| [Mody/DLC](../native/dlc_mods_content.inc) | Przyciski stopki można zbadać osobno. Checkbox wybranej karty i nazwa moda są rodzeństwem; rozwijane listy, kolejność i katalogi mają własny model. |
| [Mapa](../native/map_content.inc), [zestawy Zasad](../native/map_rules_preset_content.inc) | Zewnętrzny/wewnętrzny Wstecz mapy jest kandydatem do porównania z Twórcami. Stopka zestawów ma proste przyciski; zamknięcie bez dzieci nie ma tego podpisu. Pozostałe teksty Zasad i kraju są czytane z własnych źródeł. |

Rozszerzenie jest możliwe etapami: profil deklaracji/próbki, osobny dowód
wskaźnika i kształtu, adapter z dotychczasowymi warunkami ekranu/akcji,
celowane testy i odbiór. Nie ma podstaw do masowej wymiany wszystkich
czytników jako optymalizacji szybkości. Warunek takiego przyspieszenia
z pytania użytkownika nie został potwierdzony.

Zalecany pierwszy następny zakres to Wstecz w Wczytaj grę. Pozwala sprawdzić
ponowne użycie już prostego wariantu, bez odczytywania prywatnych danych
zapisu lub rozszerzania akcji. Gra nie jest potrzebna do zakończonego
benchmarku i przeglądu. Nie ma nowej funkcji użytkowej do próby.

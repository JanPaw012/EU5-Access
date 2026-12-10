# Tooltip w tekście elementu i aktualizacja reguł — 14 października2026

Na Core7FC2 użytkownik zgłosił dla Religii podstawowej „Nieobsługiwany
format lub źródło”. W tej samej sesji potwierdził usunięcie powtarzanej
nazwy Zasad gry i odczyt opisu trudności gracza, po którym lista utraciła
odczyt. Przygotowano dwie poprawki razem. Instalacja i następna próba
są opisane wyłącznie w najwyższym STATUS.

## Tooltip: odmowa bazowego żądania nie oznacza nieznanego formatu

Świeża kontrola potwierdziła Core7FC2/EXE C0DB i PID28752,
creation134364111150009629. [Log przygotowania](../build/reports/tooltip-preparation-28752-134364111150009629.txt)
ma stage5/age141ms/offer15ms/freeze63ms. [Wynik aktora](../build/reports/tooltip-runtime-requests-28752-134364111150009629.txt)
to COMPLETE, engine3/UNCONFIRMED, stage41, elapsed453ms; source_failure0.
Ta próba nie miała timeoutu ani utraty źródła.

[Odczytowa sonda](../build/reports/tooltip-map-source-28752-134364111150009629-20261014.txt)
zweryfikowała dokładny adres źródła z tego logu przez aktualne drzewo
wybranego kraju. Rzeczywisty TEXT: brak own text_ref/definition/cache,
obie listy callbacków Base puste, rozpoznany domyślny Extra z niepustą
referencją. Parser pełnego publicznego tekstu: OK,40 znaków,1 odnośnik.
Sonda nie eksportuje tekstu i nie wywołuje gry; foreground_proof0.
Nie utożsamiamy jej publicznego item13 z odczytem rzeczywistego fokusu NVDA.

Celowana Ghidra12.1.4 w istniejącym TEMP i niezależne instrukcje zgodnego
EXE sprawdziły Base30DF7A0, dispatch3134A90, UberE09170 i ContainerE0F780.
Ciała i instrukcje pozostają wyłącznie w TEMP. Base przy braku własnego
custom i niepustego tekstu zeruje handled6 i pomija przypisanie callbacka
Extra do wyniku. Dotychczasowe porównanie pustego data.callback z niepustą
referencją źródła błędnie zatrzymywało tę odmowę na stage41.

[tte_root_event_kind](../native/tooltip_engine.inc) dopuszcza ABSENT tylko
dla dokładnego event1D wskazującego ten sam bufor, handled0, pustych
text/widget/callback i nadal rozpoznanego Extra. Zwykłe wyniki zachowują
dotychczasową kontrolę callbacka. Caller nadal wymaga świeżych metadanych,
braku własnych właściwości i rozpoznanej rodziny widgetu. Żadne wywołanie
natywne nie zostało dodane ani zastąpione.

To odblokowuje istniejącą ścieżkę rzeczywistego TEXTu z odnośnikami:
„Podpowiedzi w tekście elementu”. Pierwsza lista czyta tekst elementu,
druga jego odnośniki; Tab i Enter otwierają rzeczywistą podpowiedź.
Ten widok nie jest przedstawiany jako body własnego popupa. Zero
odnośników daje brak tooltipu; błędny format lub limit nadal odmawia.
Nie wprowadzono specjalnego resolvera religii, kraju ani współrzędnych.

Fixtures root_absent32/0 sprawdzają produkcyjne prepare i matched
Init/Base/Destroy, odblokowanie rzeczywistego dokumentu z linkiem, zmianę
źródła/Extra/właściwości, handled1, obcy callback, typ/pointer eventu,
brak HWND i zajęty native tooltip. Engine501/0 i navigation816 PASS.
Późniejsza próba E64C potwierdziła widok tekstu i link „Prawosławie”;
próba dziecka odmówiła. [Pomiar i kolejna poprawka](tooltipy-dziecko-wlasna-warstwa-20261014.md)
opisują własny prefab dopisany do layer. Body dziecka nadal niepotwierdzone.

## Reguły: odmówiona próbka GUI zachowuje własność kontekstu

Read-only rules-tree28752 potwierdza właściwy otwarty model i10 reguł.
W pierwszym przebiegu dwie z6 próbek odmówiły przy view_stage4 po57
odczytach; cztery udane były identyczne po pominięciu samego frame.
Kod tej wczesnej odmowy odpowiada sprawdzeniu context168/update8.
Kolejny pomiar miał6/6 poprawnych, identycznych rootów przez sześć klatek.
Nie stwierdzono zmiany strony, danych Vars, canvasu ani modelu.
To potwierdza chwilowe odmowy i późniejsze poprawne źródło, nie odsłuch
nowej wersji ani każdy możliwy powód wcześniejszej utraty listy.

[Widok](../native/map_rules_view.inc) rozróżnia busy dla aktywnego update8
i przekroczenia klatki wewnątrz próbki. Wynik nadal jest FALSE: nie daje
zgody na odczyt, mowę starej wartości lub aktywację. Powód jest TLS,
resetowany przed nowym odczytem; HWND nie nadpisuje powodu workera.

[Kontroler](../native/map_rules_edit_controller.inc) przy busy nie niszczy
dokumentu, nie przesuwa pozycji/obszaru bez odczytu i anuluje potwierdzenie.
Następny jawny klawisz wymaga od początku pełnego live proof; niczego nie
ponawia automatycznie. Faktyczna utrata źródła nadal unieważnia dokument.
Timeout akcji pozostaje sprawdzany również podczas busy; pending żyje
do drain. Tło nie odczytuje stale komunikatu o niepotwierdzonym stanie
tylko dlatego, że trwa zwykła aktualizacja GUI. Keyboard gate podczas
niepotwierdzonej próbki pozostaje wyłączony.

View217 PASS, controller543/0, actor88/0, Core Werror PASS. Testy oddzielają
busy od obcej tożsamości i utrzymują brak zmiany gry przy nawigacji,
drugi Enter, brak późnego ACK i brak ponowień. Zakres viewportu, Ironman,
reset/presety i tooltipy samych Zasad pozostaje jak w [poprzednim raporcie](zasady-gry-odczyt-i-zmiana-20261014.md).

Gotowy CoreA9DCFD813AD0:
`build/EU5AccessCore.tooltip-inline-rules-busy-A9DCFD813AD0.dll`, SHA256
`A9DCFD813AD0B61F0F3045D3293F99F4DCE48018E18D07F3D08C998107486E4E`.
PDB `E8124A4F2CAA4F81A133D637CF9BAFAE842EAEE4454BDB59ACFB59E3B1AEA31E`.
Bez dodatkowego startu, kampanii lub zmian wartości przy przygotowaniu.

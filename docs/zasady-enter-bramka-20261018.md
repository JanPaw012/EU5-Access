# Zasady: odmowa Entera przed żądaniem — 18 października 2026

Użytkownik na ECFF/start39 potwierdził otwarcie Zasad. Próba wariantu
trudności nadal była zawodna: często „Enter wstrzymany… listy dostępności”,
czasem zapowiedź zmiany, lecz bez potwierdzenia po drugim Enterze.
Nie ma potwierdzonej zmiany ani przywrócenia wartości. Pojedynczy Escape
następnie zamknął Zasady i przywrócił przycisk w lobby. Użytkownik możliwie
usłyszał początek odmowy kontrolek, przerwany ogłoszeniem przycisku;
tego przejściowego komunikatu nie uznajemy za usunięty.

## Log i granica diagnozy

[Odczyt własnych logów39](../build/reports/rules-activation-evidence-41724-134368291466873127-ECFF-20261018-v39-20261018-210953-7383483.txt)
potwierdził przed/po PID41724/creation134368291466873127, EXE C0DB,
manifest4/pliki4, loadedECFF/base140713219522560/size8458240 i archive.
[Cały log](../build/reports/social-profile-activation-41724-20261018-210954.txt)
ma61 linii; id116/token22 dispatch7/native_rejection0 potwierdza wysłanie
otwarcia, nie zmianę reguły. Brak id118. Nie ma śladu osiągnięcia limitu192;
licznik obejmuje też nieudane zapisy, więc sam rozmiar pliku nie dowodzi
jego bieżącej wartości.

Dokładna fraza pochodzi z hooka i workera Core, nie aktora Zasad.
Hook odmawia Entera przy niegotowym wejściu, wieku lease>=300ms lub
niezgodnym oknie. Stary log nie rozróżnia tych przyczyn ani lokalnego
anulowania zamiaru. Brak id118 nie jest dowodem odmowy na HWND.
Nie rozszerzamy disabled/modalności/NativePick ani nie wołamy setterów.

## Świeży odczyt okna

[PDB-free RPM39](../build/reports/rules-read-timing-41724-134368291466873127-ECFF-20261018-v39-20261018-212414-4586809.txt)
z pełnym guardem sesji/plików przed/po:8 cykli,453ms,85699 odczytów,
895862 bajty. Pin gotowy4/8; stan, reguła i panel każdy3/4, pozostałe BUSY.
Udane czasy: stan3,629–3,774ms, reguła5,254–5,418ms,
panel7,374–8,651ms. Jeden spójny binder obu kierunków, po dwie próbki
i final2; inna próbka z poprawnymi obserwacjami została odrzucona w final2.
Odmowy wskazują update/frame, bez utraty modelu w tej krótkiej serii.

Reprezentant to pierwszy rzeczywiście widoczny wiersz, index0/choices5,
nie dowód aktualnego podświetlenia. Helper-local job nie potwierdza
ticketa/fokusu/pauzy/TTL ani historycznej przyczyny odmowy. Bez nazw,
wartości, prywatnych treści, PDB, wejścia, zapisów lub wywołań gry.
To pomiar odczytu, nie próba native eventu ani ocena NVDA.

## Poprawka własnego harmonogramu i diagnostyka

- [Mgr](../native/map_rules_controller.inc) oznacza serię czystego BUSY
  otwartych Zasad. Worker wybiera10ms zamiast100ms tylko przez pierwotne
  300ms tej ciągłej serii. Termin nie odnawia się po kolejnych BUSY;
  READY, utrata źródła, pending/ACK, close, fokus/pauza kończą serię.
  Generation/serial są przypięte. Nie odnawia to inputgate ani potwierdzenia.
- Po unavailable notice worker nie pomija normalnego pełnego poll własnych
  Zasad, jeżeli snapshot.mode jest0 lub12. Sam serial jest tylko routingiem;
  state2 i wszystkie świeże bramki nadal poprzedzają inputgate/akcję.
  Odrzucony Enter nie jest dodawany do kolejki ani ponawiany. Inne tryby
  zachowują dotychczasowe Sleep/continue.
- [Core](../native/eu5access_inprocess.c) zapisuje pierwszy unavailable down
  pod input_lock; worker odbiera i zeruje razem snapshot/notice. Hook nie
  wykonuje nowego I/O, mowy lub nativecall. Log ma tylko liczby:
  `input_enter_unavailable reason_bits mode gate_age_ms injected`.
  Bity:1=notready,2=age>=300,4=window mismatch,8=context-key.
  Zachowano obsługę injected, held/up, modyfikatorów i pauzy.

Są to dwie konkretne luki własnego harmonogramu, nie dowód jedynej przyczyny
każdej odmowy. Hooklease300ms, readintent300ms, confirmation15s, actor500ms
i ACK8s pozostają. Brak deferred native action. ABI gry bez zmian;
istniejąca Ghidra/instrukcje Zasad wystarczają, bez nowej dekompilacji.
Zależności: K-INPUT/K-BUSY/K-GUI/K-MODEL; K-ACTION bez zmiany kontraktu.

## Sprawdzenia i próba

[Wspólny E136](../build/reports/tooltip-rules-input-artifact-E1361F223F82-20261018.md)
zachowuje poprawkę tooltipów08F8. Core Werror i trzy suites2880 PASS;
review niezależny bez blockerów. Fixtures obejmują queue/held/firstsnapshot,
299/300/800ms, expiry bez renew, pending/ACK, fokus/pauzę/generation,
mode0 hardloss i pełny poll bez dispatch. To nie próba gry/NVDA.

Klawisze bez zmian: Prawa/Lewa wybiera kierunek, pierwszy Enter zapowiada,
drugi w15s zleca; świeży model/GUI musi potwierdzić nową wartość.
Escape anuluje zamiar albo zamyka okno. Aktualna instalacja i jeden
następny krok w STATUS; nie ponawiać udanego otwarcia/powrotu na ECFF.

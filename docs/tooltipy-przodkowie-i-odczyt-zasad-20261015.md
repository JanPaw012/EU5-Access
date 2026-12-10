# Przodkowie tooltipu i oczekujący odczyt Zasad — 15 października 2026

Użytkownik odroczył instalację85E7 i rozszerzył zlecenie o pozostałe
zasady oraz pozycje panelu. Te poprawki są teraz we wspólnymD0C4:
[nowszy raport](zasady-gry-wszystkie-zakladki-i-panel-20261015.md).
Poniższe85E7 i wyniki804/816 opisują wcześniejszy etap, bez instalacji.

Na F9F9 użytkownik otrzymał odmowę formatu/źródła dziecka „Prawosławie”.
W Zasadach Enter działa zwykle, ale raz wymagał ponowienia na Historycznym
SI; strzałki czasami nie reagują. Core85E7 przygotowany do wspólnej próby,
jeszcze niezainstalowany. Bieżąca instalacja i następny krok w STATUS.

## Tooltip: dowody i zmiana

[Metadane F9F9](../build/reports/tooltip-runtime-requests-32092-134364926635368500.txt):
root COMPLETE/stage99, jeden fragment/odnośnik. Dziecko REFUSED/stage131,
source_failure0, failure_phase1 WAIT_INITIAL_HIDDEN, ledger33. Prepare
i jego readback przeszły, kontrola własności odmówiła przed bind/register/Show.
Wcześniejsza poprawka źródła działa; ta odmowa nie jest timeoutem.

[Odczytowa sonda](../build/reports/tooltip-root-history-32092-134364926635368500-20261015.txt)
PID32092/creation134364926635368500: zgodne EXE, załadowany F9F9 i manifest4.
Własny typed cache ma jeden prefab; source/context/Extra zgodne z ledgerem.
Layer ma293 dzieci/capacity316. Nagłówek z limitem256 odmawia; proponowana
kotwica512 przechodzi. Prywatne drzewo205 węzłów:205/205 requested hidden
i canvas hidden. Bez native calls, klawiszy i prywatnych payloadów.
To dowód struktury/ukrycia, nie otwarcia ani body dziecka.

Ghidra1F4AAA0 complete=true i niezależne instrukcje z poprzedniego etapu
potwierdzają utworzenie wrappera, początkowe Hide i dopisanie do layer:
[własny prefab](tooltipy-dziecko-wlasna-warstwa-20261014.md).
Nowa delta nie dodaje ABI/callbacku gry; nie powtarzano dekompilacji.
Ciała pozostają w istniejącym TEMP.

Osobny limit512 obejmuje tylko zewnętrzną ścieżkę:

- [ttn_anchor](../native/tooltip_owned_tree.inc), przez bounded header silnika;
- [tnf_capture](../native/tooltip_natural_frame.inc) i ponowną kontrolę ścieżki;
- [tnr_path_current](../native/tooltip_natural_read.inc), także zachowaną klatkę.

Static assertion wiąże limity. Prywatne ttn_walk/tnf_walk/frontier nadal256.
Membership dokładnie raz, parent/context/root, flags/alpha/capacity/cykle,
property/idle/pending/canvas, cache/source pozostają wymagane. Bez treści
sąsiadów i bez usuwania kwarantanny starej sesji.

## Zasady: dokończenie pierwotnego odczytu

[Kontroler](../native/map_rules_edit_controller.inc) po BUSY zachowuje
wyłącznie strzałkę/Home/End/Tab lub Enter/Spację opisu bez zamiaru zmiany.
Pozycja/obszar pozostają dotychczasowe do pełnego świeżego mre_read,
po state2 okna; scope z dwiema końcowymi kontrolami pozostaje wymagany.
Termin300 ms od oryginalnego klawisza nie jest odnawiany i jest sprawdzany
także po read. Nowy klawisz zastępuje oczekujący odczyt. Właściciel,
strona/obszar/pozycja, fokus i generation pauzy muszą być zgodne.
Utrata źródła odmawia; pauza/fokus/tożsamość/termin anulują oczekiwanie.
Worker tylko podczas tego oczekiwania wraca co10 ms zamiast100 ms.
Nie skanuje nowych obszarów pamięci i nie mówi starego tekstu przy BUSY.

Enter zmiany, Lewa/Prawa, przełączenie zakładki i powrót nie są ponawiane.
[Właściciel](../native/map_rules_controller.inc) przy BUSY odrzuca queued
potwierdzenie przed anulowaniem kierunku, aby nie stało się opóźnionym
Enterem opisu. ACK/timeout/drain aktora bez zmian.

## Sprawdzenia i artefakt

- Core Werror. Silnik519/519, natural_frame91/91, kontroler804/804,
  nawigacja816/816 PASS; fixtures bez EU5/native calls/NVDA.
- Granice293/512/513, prywatne257, membership/context/cycle/capacity,
  zachowana klatka i dwie naturalne klatki. Początkowy test klatki używał
  jednej zamiast dwóch; poprawiono przygotowanie.
- Świeży tekst/pojedynczy commit, termin300 ms, kolejny klawisz,
  source/strona/fokus/pauza także podczas read, brak ponowienia zmian/ACK.
  Wspólny fixture początkowo zachował owner po utracie fokusu; poprawiono reset.
- [DLL](../build/EU5AccessCore.tooltip-anchor-rules-85E7ABF690C0.dll):
  SHA256 85E7ABF690C0427D4152CA9336432B7EE12577586BD66F8BCDC6AAEDB54DE1CC.
- [PDB](../build/EU5AccessCore.tooltip-anchor-rules-85E7ABF690C0.pdb):
  SHA256 E358A29A18AB23F37FE2C9E92733BB6896D4853DA0C30CD33DCDBC06430D3919.

Klawisze bez zmiany. Po instalacji: Religia podstawowa → lewy Alt+T →
Tab → Enter na Prawosławiu raz. Oczekujemy treści dziecka; potem osobno
Escape do rodzica/ekranu kraju. W Zasadach: Tab do Reguł, Góra/Dół i Enter
opisu. Oczekujemy bieżącej nazwy/wartości/opisu bez gubienia klawisza
przy krótkim BUSY. Body/powrót tooltipu i wygoda Zasad w85E7 wymagają
próby użytkownika. Bez zmiany reguł i bez kampanii.

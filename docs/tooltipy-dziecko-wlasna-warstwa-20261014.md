# Zagnieżdżona podpowiedź i własny prefab — 14 października 2026

Użytkownik na E64C potwierdził pierwszy widok odnośników Religii podstawowej:
treść „Prawosławie” i odnośnik o tej samej nazwie. Próba otwarcia dziecka
zamknęła panel; następne Alt+T odmawiały formatu lub źródła. Jest to
potwierdzenie tekstu elementu i listy, jeszcze nie body rzeczywistego dziecka.
Przygotowano Core20CB. Na prośbę użytkownika przed wymianą testujemy Zasady
gry na E64C. Bieżąca instalacja i następny krok wyłącznie w STATUS.

## Przyczyna pierwszej odmowy

Świeże sprawdzenie EXE, modułu i manifestu potwierdziło CoreE64C w PID11988,
creation134364765794897386. [Log aktora](../build/reports/tooltip-runtime-requests-11988-134364765794897386.txt)
ma udany root (1 segment, 40 znaków, 1 link), potem odmowę dziecka:
REFUSED/STALE, stage131/GAME_AFTER_BUILD, source_failure1, phase15/QUARANTINE,
ledger33. Odczyt źródła odmówił zaraz po canonical C35DC0, przed bind,
rejestracją i Show. Nie był to timeout. Pool częściowego buildera pozostał
w kwarantannie, blokując następne żądania; nie wyłączono jej ręcznie.

[Sonda rzeczywistego źródła](../build/reports/tooltip-map-source-11988-134364765794897386-20261014.txt)
nadal rozpoznaje ten sam actual TEXT i jeden link. Dodatkowa
[sonda historii własnego dokumentu](../build/reports/tooltip-root-history-11988-134364765794897386-20261014.txt)
odczytuje tylko ograniczone struktury naszej DLL przez pasujący własny PDB.
Porównuje zachowany dokument ostatniego żądania nazw liczników ze świeżym
mp_snapshot, po sprawdzeniu owner/context/model. To historyczna kopia do
diagnostyki, a nie uprawnienie do aktywacji.

Jedyna różnica całego MapDocument: layer_children292→293, bez usunięcia
lub przestawienia dotychczasowych pozycji; adres tablicy bez zmiany.
Dopisany prefab58f3b31db00 ma VT656D6E8, flags4018, ten sam layer/context.
Dokładnie ten prefab wskazuje wrapper642DB10 prywatnego poola głębokości1,
przypisany do źródła58e7a8d4800. Ledger potwierdza build_attempted1,
after_proved0/prepared0. Zachowany przed builderem effective Extra jest
identyczny z bieżącym, mode1; callback nie zmienił się. Vars, wszystkie
ścieżki, modalność, root_table, root_children oraz pozostały proof są zgodne.

Celowana Ghidra12.1.4, zgodny EXE i istniejący projekt TEMP:
1F4AAA0:41E complete=true. Ghidra pokazuje stworzenie wrappera642DB10,
uzyskanie prefaba, początkowe Hide30DCEA0 i dopisanie cache row
{actual_TEXT,wrapper}. Niezależne instrukcje Capstone potwierdzają tę
kolejność i ABI. Ciała i instrukcje pozostają wyłącznie w
TEMP/eu5-ghidra-static/tooltip-child-layer-20261014.txt oraz
tooltip-child-cache-instructions-20261014.txt. Samo podłączenie do layer
potwierdza RPM, nie wnioskujemy go wyłącznie z RTTI ani dekompilacji cache.

## Poprawka źródła

[tooltip_map_layer.inc](../native/tooltip_map_layer.inc) dopuszcza wyłącznie
wzrost końca layer_children przez potwierdzone prywatne prefaby. Cała reszta
MapDocument pozostaje identyczna. Zachowuje kolejność i wszystkie dawne
elementy; usunięcie, zamiana, obcy nowy element lub zmiana innego pola odmawia.
Realokacja tablicy jest dozwolona tylko wraz z takim potwierdzonym dopisaniem.

Każdy dodany prefab wymaga jednego dopasowania w resident cache, dokładnego
wrappera, prawdziwego source TEXT/context, powiązanego managera EU5,
seriala, stałej własnej tablicy8 i jej allocatora, reciprocal parent/context
oraz wykluczenia native candidate. Nazwa prefaba ani typ tooltipu nie są
whitelistą. Własność nie dowodzi widoczności lub uprawnienia do Show.
Kwarantanna nie jest czyszczona przez ten czytnik.

[ttm_source_snapshot](../native/tooltip_map_source.inc) pobiera świeży
MapDocument i po tym porównaniu używa lokalnego widoku z tym dokumentem.
Frozen i źródłowy MapUi nie są modyfikowane. Wszystkie dotychczasowe czytniki
kraju, strony, itemu, tekstu, fokusu, modalności i powierzchni sprawdzają
bieżący graf. Jeden czysty scope kończy się dwoma świeżymi odczytami każdej
zależności; nie przechodzi przez native call ani klatkę. Zwykłe aktory
menu/mapy nadal używają pierwotnych ścisłych porównań.

Odczytowa próba tej kontroli na rzeczywistym dopisanym prefabie:
compatible1/dependency_checked1, 996 zakresów, reason0; native_calls0,
private_payloads0, source_action_proof0. Nie jest to nowe otwarcie dziecka,
pomiar jego naturalnej klatki, ukrycia ani odsłuch NVDA.

## Sprawdzenia i artefakt

- Core z Werror; map_layer72/72, engine501/501, navigation816/816 PASS.
- [Fixture](../tools/tooltip_map_layer_selftest.c): rzeczywiste własne
  struktury/RPM, jedno i dwa prywatne dopisania, realokacja, zachowany
  dokument i kwarantanna, obcy element, zmiana modelu/modalności/rootów,
  kolejności, cache, source/context, duplikat i zmiana podczas finalizacji.
- [DLL](../build/EU5AccessCore.tooltip-own-layer-20CB692FDC01.dll):
  SHA25620CB692FDC014F3A7BA894E24D71CBEDDE850C876C677994ECD5B5CA7AA9604F.
- [PDB](../build/EU5AccessCore.tooltip-own-layer-20CB692FDC01.pdb):
  SHA2568A259968141291AF7C3D17870BEBC3C6D31E6FD2CA7A994F93A164B1097AA649.

DLL zawiera wcześniejsze poprawki E64C. Nowy naturalny odczyt dziecka,
kolejne warstwy i powrót wymagają próby po instalacji. Klawisze bez zmiany:
lewy Alt+T, Tab do odnośników, Enter dziecko, Escape do rodzica, kolejny
Escape do kraju. Brak pomiarów wszystkich ekranów, formatów i języków.

Sonda RootHistory jest przypięta do E64C i pasującej kopii własnych symboli;
nie służy do innej DLL bez nowego sprawdzenia. Nie wykonała wejścia,
zapisu pamięci gry ani wywołania natywnego. Start30 przygotowany, niewykonany;
każdy start asystenta wymaga osobnej nowej jednorazowej zgody terminalowej.

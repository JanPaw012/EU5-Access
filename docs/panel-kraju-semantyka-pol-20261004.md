# Panel kraju — semantyka publicznych pól, 4 października 2026

Zakres: odczyt zgodnych definicji GUI i polskiej lokalizacji, istniejących
raportów oraz `native/map_country_panel.inc`. Bez nowych pomiarów procesu,
native wywołań, Ghidry, kompilacji i testów. Nie zmieniono czytnika panelu;
jego integrację prowadzi root. Użytkownik potwierdził z NVDA drzewo,
wybór kraju oraz cztery obszary i zakładki w CoreE816, a następnie zgłosił
treści wyglądające na ucięte, nieodczytane pozycje i liczby bez kontekstu.
Tooltipy są wykluczone.

## Źródła i ograniczenie dowodu

Instalacja zgodna z najnowszą kontrolą prowadzącego i najwyższym STATUS:
`C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V`;
kontrakt EXE C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF.
W tym przeglądzie nie powtórzono kontroli EXE, manifestu ani procesu.

Skróty źródeł:

- **Lobby**: `game/in_game/gui/multiplayer_lobby.gui`.
- **Header**: `game/in_game/gui/country_header.gui`.
- **Population**: `game/in_game/gui/shared/population_tooltip.gui`.
- **Windows**: `game/in_game/gui/shared/windows.gui`.
- **Diplomacy**: `game/in_game/gui/diplomacy_lateralview.gui`.
- **PL**: `game/main_menu/localization/polish/`.
- Pomiar już wykonany: [country-panel-four-areas-22292](../build/reports/country-panel-four-areas-22292-20261004.txt)
  oraz [selected-panel-path-22292](../build/reports/selected-panel-path-22292-20261004.txt).

Definicja GUI ustala rolę i kolejność deklaracji, ale sama nie dowodzi
bieżącej widoczności, żywego indeksu potomka ani tożsamości danego kraju.
Każde przypisanie roli wymaga istniejącego layout proof: wybrany
provider/fullref → CountryDB → jedyny członek źródła, kontekst Country
panelu, enum actual GameLobby oraz dokładnie jedna widoczna gałąź.
Ścieżki RPM wykazane dla Podsumowania nie są automatycznie ścieżkami Kraj,
Dyplomacja lub Zawartość. Nie czytamy niewidocznych potomków, tooltipów,
opisów z hover ani danych EDIT.

## „Grec” nie jest dowodem ucięcia

PL `cultural_and_languages_l_polish.yml:55` zawiera dosłownie
`greek_culture: "Grec"`; ten sam plik w linii553 ma
`greek_language: "Grec"`. W istniejącej sondzie publiczny TEXT node168
ma już długość4 i treść `Grec`, a świeży odczyt jest zgodny. Parser mowy
nie skrócił tej próbki.

Podsumowanie korzysta z `PopsPiechartWidget.GetOwner.GetCulture.GetName`
(Population82), Kraj z `GameLobby.GetSelectedCountry.GetCulture.GetNameWithNoTooltip`
(Lobby3342). Zastąpienie GetName przez wariant bez tooltipu samo w sobie
nie zmienia treści klucza lokalizacji. Nie należy zgadywać rozwinięcia
ani podmieniać lokalizacji użytkownika.

Inny, rzeczywiście ograniczony getter jest w nagłówku: Lobby2176 używa
`Character.GetNameToFit(29,yes)`. To nazwa dopasowana przez grę, nie pełna
nazwa gwarantowana przez czytnik. Nazwy zwykłych długich pól oraz opis
kraju mają inne kontrakty. Warto oddzielić błędy parsera/odczytu od
takich ograniczeń źródła; samo brzmienie krótkiego słowa nie rozstrzyga
przyczyny.

## Wspólny nagłówek

Obecny czytnik najpierw dodaje nagłówek, potem aktywną zakładkę. To
przewidywalna kolejność, ale oznacza powtórzenie danych wspólnych podczas
zmiany strony. W istniejącym pomiarze nagłówek ma11 pozycji.

| Kolejność | Rola publicznego pola | Źródło | Prezentacja |
| --- | --- | --- | --- |
| 1 | Nazwa kraju | Lobby1901, `Country.GetLongNameWithNoTooltip` | Sam pełny tekst nazwy. |
| 2 | Władca lub regent | Header94, Lobby2176 | `Władca lub regent: <nazwa>`; nazwa z GetNameToFit ma ograniczenie29. |
| 3 | Wiek | Lobby2181, `Character.GetAge` | `Wiek władcy lub regenta: <wiek>`. |
| 4–6 | Administracja, dyplomacja, wojskowość postaci | `character_abilities`; istniejący exact adm/dip/mil ROW proof w czytniku | Zachować trzy rozróżnione etykiety zdolności. |
| 7 | Liczba posiadanych lokacji | Lobby2240, `GetOwnedLocationCount` | `Posiadane lokacje: <liczba>`. |
| 8 | Cała ludność | Lobby2262, `GetTotalPopulation` | `Ludność: <wartość gry>`; nie przeliczać M/K bez osobnego kontraktu. |
| 9 | Cała baza podatkowa | Lobby2332, `GetTotalTaxBase` | `Baza podatkowa: <wartość>`. |
| 10 | Łączna siła armii i potencjalnych poborów | Lobby2361, `GetTotalArmyStrengthAndPotentialLevies` | Nie nazywać tej sumy samą aktualną armią. |
| 11 | Siła floty | Lobby2391, `GetNavyStrength` | `Siła floty: <wartość>`. |

Pięć pól liczbowych to pary liczba–ikona w definicji, ale znaczenie wynika
z powyższych wyrażeń getterów, a nie wyglądu ikony. Istniejące exact
ścieżki `mpp_item_label` dla tych pól są poparte pomiarem. Nazwa typu
rządu, rodzaju kraju i rangi (Lobby1945/1968/1994) jest tutaj reprezentowana
ikonami; nie dopisywać ich nazw na podstawie obrazów. Nagłówek może mieć
także `+N` w relacjach `vassalizing` (2043/2066). Nie utożsamiać tego
z liczbą wszystkich relacji ani z dowolnym innym licznikiem headera.

## Podsumowanie

Kolejność deklaracji Lobby2553–2867:

| Kolejność | Publiczna zawartość | Źródło | Zastosowanie etykiety |
| --- | --- | --- | --- |
| 1 | Nazwa stanu i jego względna siła | Lobby2579 → Population547/586/588: `Estate.GetLongName`, `GetRelativePower|%2` | Grupować nazwę i procent jako jeden opisany wpis; np. `Wpływy stanu <publiczna nazwa>: <procent>`. Nie przypisywać każdego procentu automatycznie koronie. |
| 2 | Kultura podstawowa i jej nazwa | Lobby2592 → Population81/82 | `Kultura podstawowa: <nazwa>`. |
| 3 | Religia podstawowa i jej nazwa | Lobby2604 → Population170/171 | `Religia podstawowa: <nazwa>`. |
| 4 | Premie krajowe i ich liczba | Lobby2684/2690: `GetAmountUniqueContentFlavor`, key `COUNTRY_SPECIFIC_LOBBY_DESCRIPTION_TT` | **`Premie krajowe: <liczba>`**, zgodnie z widocznym podpisem PL core360. Obecna etykieta „Unikalna zawartość krajowa” jest szersza niż podpis tej pozycji. |
| 5 | Publiczny tytuł związanych DLC, jeśli obecny | Lobby2738 `GetRelatedDLCTitle` | Sam tytuł; ikony DLC nie są ich tekstowymi nazwami. |
| 6 | Do7 publicznych kart wyróżnionej zawartości | Lobby2770, typ `unique_content_item`918 | Nazwa970 i link976 należą do tej samej karty; zachować kontekst, bez danych jej tooltipu. |
| 7 | Liczba wydarzeń krajowych | Lobby2825 `GetEventsAmountUniqueContent` | `Wydarzenia krajowe: <liczba>`; PL core358 potwierdza nazwę. |
| 8 | Dynamiczne liczniki kategorii | Lobby2856 → typ `unique_content_type_category_item`, count387 | Pozostają pominięte do osobnego typowanego odczytu nazwy; patrz niżej. |

Population zawiera słowo Tooltip w nazwie szablonu, ale te trzy kompaktowe
wykresy są tu rzeczywiście osadzone jako widoczne karty. Czytane nazwy
i procenty są ich publicznym TEXT, nie treścią tooltipu. Wycinki wykresów,
procenty kultur/religii oraz ukryte listy nie stają się publiczną listą
przez samą deklarację datamodel.

W istniejącym pomiarze widoczna nazwa stanu i12.58% są odrębnymi pozycjami
152/153; kultura167/168 i religia182/183 także rozdzielono. Stąd można
uzyskać spójną parę bez nowych native getterów, po zachowaniu obu cached
tożsamości, ich przodków i świeżej walidacji obu TEXT. Nie łączyć par
wyłącznie na podstawie kolejności dwóch wpisów w płaskiej tablicy.

Dynamiczne karty używają `UniqueContentTypeCategory.GetItems` oraz licznika
jego rozmiaru, a nazwę `GetConcept.GetName` deklarują tylko w tooltipie
(Lobby52). `mpp_unlabelled_category` obecnie pomija dokładną gałąź
Overview `[1,0,4,1,i>=1,0,1]` i zlicza pominięte wartości. Liczba16
pochodzi z jednej próbki; nie hardkodować16 ani nazw z kolejności ikon.
Stała pierwsza karta wydarzeń ma osobny override i pozostaje czytana.

## Kraj

Lobby3027–3995 dostarcza następującą kolejność. Etykiety są widocznymi
TEXT lub jawnie określonymi znaczeniami ich wyrażeń. PL
`game_concepts_l_polish.yml` ustala polskie nazwy wskazane w tabeli.

| Kolejność | Etykieta | Wartość i dokładne linie Lobby | Znaczenie jednostki |
| --- | --- | --- | --- |
| 1 | Stolica | podpis3080, `GetCapital.GetName`3085 | Nazwa lokacji, nie numer/ikona stolicy. |
| 2 | Prestiż | podpis3154, `GetCurrencyValue('prestige')`3160 | Wartość podana przez grę; nie procent. |
| 3 | Stabilność | podpis3250, fixed currency3255 | Dwa miejsca według formatu `|2`; ikona plus/minus nie jest osobną liczbą. |
| 4 | Prawomocność | podpis3300, fixed currency3305 | Definicja jawnie dopisuje `%`; zachować procent. |
| 5 | Kultura podstawowa | podpis3337, nazwa3342 | `GetNameWithNoTooltip`. |
| 6 | Religia podstawowa | podpis3368, nazwa3373 | `GetNameWithNoTooltip`. |
| 7 | Język dworu | podpis3411, nazwa3416 | `GetNameWithNoTooltip`. |
| 8 | Język liturgiczny | podpis3441, nazwa3446 | `GetNameWithNoTooltip`. |
| 9 | Antagonizm | podpis3487, `GetDiplomacy.GetAntagonismTowards(GameLobby.GetSelectedCountry)`3492 | Taką właśnie relację definiuje GUI; nie zamieniać jej na sumę antagonizmu wobec wszystkich krajów. |
| 10 | Projekcja siły | podpis3518, `Country.GetPowerProjection|1`3523 | Jedno miejsce według formatu, nie liczba armii. |
| 11 | Instytucje | podpis3612, `GetInstitutionEmbracedCount/GetInstitutionActiveCount`3618 | **Przyjęte / aktywne**, nie dwa osobne nieopisane numery. |
| 12 | Zakon rycerski, jeśli rzeczywiście widoczny | warunek3669, podpis3679, nazwa3685 | Pole opcjonalne, nie placeholder. |
| 13 | Wartości społeczne | podpis3709, `GetSocietalValueCount`3715 | Liczba wartości; opis znajduje się w tooltipie i jest wykluczony. |
| 14 | Prawa | podpis3769, `GetGovernment.GetPoliciesCount|0`3773 | Licznik polityk zdefiniowany w GUI, nie rozmiar całego katalogu praw. |
| 15 | Reformy | podpis3860, `GameLobby.GetReformsCount|0`3864 | Zachować rzeczywistą liczbę z tekstu. |

Polskie podpisy istotne dla kontekstu: Prawomocność (concepts918),
Projekcja siły649, Wartości społeczne1519, Język dworu455 i Język
liturgiczny443. Etykiety powinny pochodzić ze świeżych publicznych podpisów
tego samego pola, a stała polska nazwa jest fallbackiem wyłącznie dla
udowodnionej roli/ścieżki w tym polskim profilu.

`subheader_unified_icon` jest zdefiniowany w Windows956: ikona, a następnie
vbox z osobnym górnym i dolnym wierszem TEXT. To kontrakt **pary**,
nie podstawienie znaczenia ikony. Przed scaleniem trzeba potwierdzić
żywy ancestor/schema tej pary. Sama treść „0” albo fakt, że poprzedni
wpis nazywa się Stabilność, nie wystarcza.

Nie dodawać listy zaawansowań, preferencji epok, opisów instytucji ani
wartości społecznych: Lobby3554/3592/3637/3656 i modele tych szczegółów
znajdują się w tooltipach. Prawa i reformy mają dalej serie ikon
(datamodel3790/3881), bez publicznych podpisów nazw wybranych wpisów
w przeglądanym bloku. Ich ikon nie wolno przedstawiać jako odczytanych
nazw polityk/reform.

## Zawartość

Lobby2870–2971 używa widocznego scrolla. Publiczny stan pusty ma key
`UNIQUE_CONTENT_LIST_EMPTY`2901 (PL lists1292). Kolejność to kategorie
z `GameLobby.GetUniqueContentCategories`2913; każda niepusta kategoria
ma **widoczną nazwę** `UniqueContentCategory.GetName`2934 i **widoczny
licznik** `GetDataModelSize(GetUniqueContentItems)`2937. Nazwę i licznik
należy prezentować razem, zachowując kolejność datamodelu.

To inny kontrakt niż pomijane Overview `UniqueContentTypeCategory`.
Nie rozszerzać `omitted_category_counts` na Zawartość. Wewnątrz kategorii
lista jest widoczna tylko przy `Vars.HasValue('category', GetName)`2946.
Odczyt aktywnej zakładki nie oznacza, że każda zwinięta lista jest widoczna.
Nie rozwijać kategorii automatycznie i nie czytać jej ukrytych pozycji.

Widoczna karta `unique_content_item` ma publiczną nazwę970 i link976.
Oba teksty można czytać w obrębie tej samej karty; kategorie, epoki, DLC
i nazwy typów reprezentowane wyłącznie ikoną lub tooltipem pozostają
poza odczytem. Użyteczny minimalny porządek: `Nazwa kategorii: liczba`,
a dalej tylko rzeczywiście widoczne karty tej kategorii.

## Dyplomacja

Lobby3997–4208 najpierw deklaruje widoczne członkostwa w organizacjach
międzynarodowych, potem `GameLobby.GetDiplomaticRelations`4187.
Organizacje są przyciskami/ikonami; nazwy i opisy w tooltipach nie
stanowią publicznego TEXT. Jedyny jawny stały tekst liczbowy tego bloku
to `+GetRelationOverUILimit(size)`4119, widoczny dopiero po przekroczeniu
limitu4121. Udowodniona etykieta: **„Pozostałe organizacje międzynarodowe”**;
nie traktować tej liczby jako wszystkich organizacji.

`relation_type_item` (Diplomacy1888) ma nagłówek z ikoną
`RelationTypeItem.AccessIcon`, opcjonalny publiczny `GetExtraInfo`2129,
ikonowe kraje w `GetRelations` i `+N`2240 nad11 wpisów. Nazwa kategorii
`RelationTypeItem.GetName` występuje w tooltipie2151. Bez osobnego
typowanego publicznego name contract liczba `+N` nie ma wiarygodnego
podpisu rodzaju relacji. Nie zgadywać kategorii z ikony ani kolejności
dynamicznych wierszy i nie czytać nazw krajów z ich tooltipów.

Publiczny `GetExtraInfo` można zachować tylko ze świeżo rozpoznanym
wierszem; nie przedstawiać samej daty/liczby jako kompletnego opisu
stosunku. Na obecnym kontrakcie ograniczenie tej części należy ogłosić
jednym komunikatem, zamiast oferować nieopisane `+N` jako informacje
o kraju. To wymaga osobnego guardowanego typu wiersza; nie należy
filtrować wszystkich liczb w zakładce heurystycznie.

## Opis

Lobby2973–3025 deklaruje pojedynczy `text_multi` z
`LobbyView.GetSelectedPlayable.GetCountry.GetHistoryDesc`2987.
To tekst historii. Zachować akapity, usuwać wyłącznie rozpoznaną składnię
stylu i dzielić na niepuste fragmenty do1800 WCHAR. Nie dodawać etykiety
„Tekst” przed kolejnymi fragmentami. Nie czytać opisu przez podobnie
nazwany model z innego kraju ani zastępować tekstem tooltipu.

## Kontrakt minimalnej poprawy prezentacji

1. Zachować schema/type/path proof, cached identities i świeżą walidację.
   Rozpoznanie grupy pól nie może opierać się wyłącznie na etykiecie.
2. Dla pary podpis–wartość przechowywać obie tożsamości. Odczyt wąski
   sprawdza oba TEXT i przodków; jedna pozycja mówi `Podpis: wartość`.
   Nie wykonywać pełnego snapshotu na każdej strzałce.
3. Pole wielowierszowe dzielić po oczyszczeniu pełnego publicznego tekstu,
   zachowując node, offset i długość. Podpis stosować tylko przy pierwszym
   fragmencie; nie ucinać treści do rozmiaru mowy ani nie uznawać widocznej
   nazwy dopasowanej przez GetNameToFit za pełną nazwę.
4. Nieopisane dynamiczne liczby pomijać tylko w udowodnionych gałęziach,
   z jedną końcową informacją o ograniczeniu. Czytelne pary Zawartości
   i Kraj nie należą do tego wyjątku.
5. Pojedynczy błąd publicznego TEXT pozostaje błędem konkretnego pola.
   Dalej dostępna jest nawigacja, inne pola i Tab; brak odczytu nie
   uruchamia native akcji ani nie daje prawa do odczytu ukrytego payloadu.

Najmniejsza już uzasadniona korekta label-mapping to Premie krajowe
zamiast szerokiego Unikalna zawartość krajowa oraz scalanie zmierzonych
par Podsumowania. Dla pozostałych zakładek powyższy porządek jest
kontraktem zasobowym do skorelowania z aktualnym bounded grafem;
nie wdrożono zgadywanych żywych ścieżek. Brak nowych wyników technicznych
lub NVDA dla tej proponowanej poprawy.

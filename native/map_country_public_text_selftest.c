/* Scoped public presentation parser fixtures; no EU5, memory reads, native
 * calls, game actions or private values. Live samples: selected22292 report
 * i widoczny Opis w country-panel-current-20748-20261004.txt:55. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "map_country_public_text.inc"
#define FMT L"\x0015"
#define RESET FMT L"!"
#define ICON L"\x0016"
static unsigned passed,failed;
#define CHECK(condition) do { if(condition) ++passed; else {++failed;fprintf(stderr,"FAIL line %u: %s\n",(unsigned)__LINE__,#condition);} } while(0)
static void mpt_text_accept(const WCHAR *input,const WCHAR *expected) {
    WCHAR text[512]={0};
    unsigned count=(unsigned)wcslen(input);
    CHECK(count<sizeof(text)/sizeof(text[0]));
    if(count>=sizeof(text)/sizeof(text[0])) return;
    wmemcpy(text,input,count+1u);
    CHECK(mpp_plain_public_text(text,(unsigned)(sizeof(text)/sizeof(text[0]))));
    CHECK(!wcscmp(text,expected));
}
static void mpt_text_reject(const WCHAR *input) {
    WCHAR text[512]={0};unsigned count=(unsigned)wcslen(input);
    CHECK(count<sizeof(text)/sizeof(text[0]));
    if(count>=sizeof(text)/sizeof(text[0])) return;
    wmemcpy(text,input,count+1u);
    CHECK(!mpp_plain_public_text(text,(unsigned)(sizeof(text)/sizeof(text[0]))));
    CHECK(!text[0]);
}
static void mpt_character_name_styles(void) {
    /* Synthetic visible names in the resource-backed Character wrapper.
     * A name style may nest inside the link without losing ordinary words,
     * punctuation or paragraphs. No current person's name is a fixture. */
    mpt_text_accept(FMT L"TOOLTIP:CHARACTER,42 " FMT L"L; "
        FMT L"character_name Jan" RESET L" " FMT L"regnal_name III" RESET L" "
        FMT L"lastname Próbny" RESET FMT L"suffix_name , senior" RESET RESET RESET
        L"\r\nDrugi akapit: regnal_name lastname suffix_name.",
        L"Jan III Próbny, senior\r\nDrugi akapit: regnal_name lastname suffix_name.");
    mpt_text_accept(L"#TOOLTIP:CHARACTER,42 #L; #character_name Jan#! "
        L"#regnal_name III#! #lastname Próbny#!#suffix_name , senior#!#!#!",
        L"Jan III Próbny, senior");
    mpt_text_accept(FMT L"TOOLTIP:CHARACTER,42 " FMT L"character_name "
        FMT L"regnal_name III" RESET L" " FMT L"lastname Próbny" RESET
        FMT L"suffix_name , senior" RESET RESET RESET,L"III Próbny, senior");
    static const WCHAR *const styles[]={L"regnal_name",L"lastname",L"suffix_name"};
    WCHAR raw[512]={0};
    for(unsigned i=0u;i<sizeof(styles)/sizeof(styles[0]);++i) {
        int count=swprintf(raw,512u,L"%lsTOOLTIP:CHARACTER,42 %ls%ls Nazwa%ls%ls",FMT,FMT,styles[i],RESET,RESET);
        CHECK(count>0 && count<512);mpt_text_accept(raw,L"Nazwa");
        count=swprintf(raw,512u,L"#TOOLTIP:CHARACTER,42 #%ls Nazwa#!",styles[i]);
        CHECK(count>0 && count<512);mpt_text_reject(raw); /* Outer reset missing. */
        count=swprintf(raw,512u,L"%ls%ls Nazwa#!",FMT,styles[i]);
        CHECK(count>0 && count<512);mpt_text_reject(raw); /* Wrong marker kind. */
        count=swprintf(raw,512u,L"#%ls",styles[i]);
        CHECK(count>0 && count<512);mpt_text_reject(raw); /* No body separator. */
        count=swprintf(raw,512u,L"#%lsx Nazwa#!",styles[i]);
        CHECK(count>0 && count<512);mpt_text_reject(raw); /* Exact names only. */
    }
    mpt_text_reject(FMT L"TOOLTIP:CHARACTER,invalid " FMT L"regnal_name III" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:CHARACTER,42 " FMT L"lastname Próbny" RESET RESET RESET);
    mpt_text_reject(FMT L"prefix_name Niepotwierdzony" RESET);
}
static void mpt_measured_content_names(void) {
    /* Exact public spellings from national-bonuses/orthodoxy33080. The
     * engine typo, accents and NBSP are deliberately retained as measured. */
    static const struct {const WCHAR *family,*type_key,*type_caption;} families[]={
        {L"BUILDING_TYPE",L"building_type",L"Typ\x00A0" L"budowli"},
        {L"DISASTER_TYPE",L"disaster",L"Katastrofa"},
        {L"BUREAUCRACY_TYPE",L"bureaucracy",L"Biurokracja"},
        {L"CHARACTER_INTERACTION",L"character_interaction",L"Interakcja\x00A0" L"postaci"},
        {L"SOCIETAL_VALUE",L"societal_value",L"Wartość\x00A0" L"społeczna"},
        {L"SUBJECT_TYPE",L"subject_type",L"Typ\x00A0" L"poddanego"},
        {L"LAW",L"law",L"Prawo"},
        {L"CABINET_ACTION",L"cabinet_action",L"Działanie\x00A0" L"gabinetu"}
    };
    static const struct {unsigned family;const WCHAR *key,*caption;} names[]={
        {0u,L"aqueduct_system",L"System akweduktów"},{0u,L"hippodrome",L"Hippodrom"},
        {1u,L"fate_of_the_phoenix",L"Losy Feniksa"},{1u,L"byzantine_succession_crisis",L"Bizantyjskieka sukcesja"},
        {2u,L"nomos_empsychos_bureaucracy",L"Nómos Émpsychos"},{2u,L"honorary_titles_bureaucracy",L"Tytuły honorowe"},
        {2u,L"court_eunuchs_bureaucracy",L"Eunuchowie dworscy"},{2u,L"ritualistic_court_bureaucracy",L"Dwór rytualistyczny"},
        {2u,L"sixty_books_of_the_basilika_bureaucracy",L"Księgi Basiliká"},{2u,L"romanitas_bureaucracy",L"Romanitas"},
        {2u,L"imperial_senate_bureaucracy",L"Senat cesarski"},{2u,L"kephalai_bureaucracy",L"Kephalai"},
        {2u,L"magister_militum_bureaucracy",L"Strategarchia"},{2u,L"themata_bureaucracy",L"Thémata"},
        {2u,L"allelengyon_bureaucracy",L"Allelengyon"},
        {3u,L"assign_despot",L"Przypisz jako Despótēs"},{3u,L"compose_strategikon",L"Utwórz stratēgikon"},
        {4u,L"latinization_vs_hellenization",L"Latinitas kontra Rōmanismós"},{5u,L"pronoia",L"Pronoia"},
        {6u,L"patriarchate_law",L"Rola patriarchatu"},{0u,L"orthodox_monastery",L"Klasztor prawosławny"},
        {7u,L"support_patriarchate",L"Poparcie dla patriarchatu"}
    };
    WCHAR raw[512]={0};
    for(unsigned i=0u;i<sizeof(names)/sizeof(names[0]);++i) {
        int count=swprintf(raw,512u,L"%lsTOOLTIP:%ls,%ls %lsL; %ls%ls%ls",FMT,families[names[i].family].family,
            names[i].key,FMT,names[i].caption,RESET,RESET);
        CHECK(count>0 && count<512);mpt_text_accept(raw,names[i].caption);
    }
    for(unsigned i=0u;i<sizeof(families)/sizeof(families[0]);++i) {
        int count=swprintf(raw,512u,L"%lse; %lsTOOLTIP:GAME_CONCEPT,%ls %ls%ls%ls",FMT,FMT,
            families[i].type_key,families[i].type_caption,RESET,RESET);
        CHECK(count>0 && count<512);mpt_text_accept(raw,families[i].type_caption);
        const WCHAR *key=NULL,*caption=NULL;
        for(unsigned n=0u;n<sizeof(names)/sizeof(names[0]);++n)if(names[n].family==i){key=names[n].key;caption=names[n].caption;break;}
        CHECK(key && caption);
        count=swprintf(raw,512u,L"#TOOLTIP:%ls,%ls #L; %ls#!#!",families[i].family,key,caption);
        CHECK(count>0 && count<512);mpt_text_accept(raw,caption);
        count=swprintf(raw,512u,L"%lsTOOLTIP:%ls,Invalid %lsL; Nazwa%ls%ls",FMT,families[i].family,FMT,RESET,RESET);
        CHECK(count>0 && count<512);mpt_text_reject(raw);
        count=swprintf(raw,512u,L"%lsTOOLTIP:%lsS,%ls %lsL; Nazwa%ls%ls",FMT,families[i].family,key,FMT,RESET,RESET);
        CHECK(count>0 && count<512);mpt_text_reject(raw);
        count=swprintf(raw,512u,L"%lsTOOLTIP:%ls,%ls %lsL; Nazwa%ls",FMT,families[i].family,key,FMT,RESET);
        CHECK(count>0 && count<512);mpt_text_reject(raw);
    }
}
static void mpt_static_content_templates(void) {
    /* publicname-family-coverage-20261004.md. Synthetic substitutions in
     * statically proved tooltip_structs:
     * #TOOLTIP:FAMILY,$DESC_KEY$ $KEY_LOC|L$#!. These keys/captions are
     * fixture values, not runtime Items, hidden names or localized output. */
    static const struct {const WCHAR *family,*key,*caption;} rows[]={
        {L"LEVY_SETUP",L"synthetic_levy_setup",L"Przykładowy pobór"},
        {L"ESTATE_PRIVILEGE",L"synthetic_estate_privilege",L"Przykładowy przywilej"},
        {L"SITUATION",L"synthetic_situation",L"Przykładowa sytuacja"},
        {L"FORMABLE_COUNTRY",L"synthetic_formable_country",L"Przykładowy kraj"},
        {L"RELIGIOUS_ASPECT",L"synthetic_religious_aspect",L"Przykładowy aspekt"},
        {L"OMEN",L"synthetic_omen",L"Przykładowy omen"}
    };
    static const WCHAR *const invalid_keys[]={L"",L"1invalid",L"Invalid",L"invalid-key",L"invalid.key",L"invalid/key"};
    WCHAR raw[512]={0},lower_family[48]={0},long_key[98]={0};
    for(unsigned i=0u;i<sizeof(rows)/sizeof(rows[0]);++i) {
        int count=swprintf(raw,512u,L"#TOOLTIP:%ls,%ls #L; %ls#!#!",rows[i].family,rows[i].key,rows[i].caption);
        CHECK(count>0 && count<512);mpt_text_accept(raw,rows[i].caption);
        count=swprintf(raw,512u,L"%lsTOOLTIP:%ls,%ls %lsL; %ls%ls%ls",FMT,rows[i].family,rows[i].key,FMT,rows[i].caption,RESET,RESET);
        CHECK(count>0 && count<512);mpt_text_accept(raw,rows[i].caption);
        count=swprintf(raw,512u,L"#TOOLTIP:%ls,%ls #L; #italic %ls#!#!#!",rows[i].family,rows[i].key,rows[i].caption);
        CHECK(count>0 && count<512);mpt_text_accept(raw,rows[i].caption);
        count=swprintf(raw,512u,L"%lsTOOLTIP:%ls,%ls %lsL; %lsitalic %ls%ls%ls%ls",FMT,rows[i].family,rows[i].key,FMT,FMT,rows[i].caption,RESET,RESET,RESET);
        CHECK(count>0 && count<512);mpt_text_accept(raw,rows[i].caption);
        for(unsigned k=0u;k<sizeof(invalid_keys)/sizeof(invalid_keys[0]);++k) {
            count=swprintf(raw,512u,L"%lsTOOLTIP:%ls,%ls %lsL; Nazwa%ls%ls",FMT,rows[i].family,invalid_keys[k],FMT,RESET,RESET);
            CHECK(count>0 && count<512);mpt_text_reject(raw);
        }
        wcscpy(lower_family,rows[i].family);lower_family[0]+=(L'a'-L'A');
        count=swprintf(raw,512u,L"%lsTOOLTIP:%ls,%ls %lsL; Nazwa%ls%ls",FMT,lower_family,rows[i].key,FMT,RESET,RESET);
        CHECK(count>0 && count<512);mpt_text_reject(raw);
        count=swprintf(raw,512u,L"%lsTOOLTIP:%lsS,%ls %lsL; Nazwa%ls%ls",FMT,rows[i].family,rows[i].key,FMT,RESET,RESET);
        CHECK(count>0 && count<512);mpt_text_reject(raw);
        count=swprintf(raw,512u,L"%lsTOOLTIP:%ls,%ls %lsL; Nazwa%ls",FMT,rows[i].family,rows[i].key,FMT,RESET);
        CHECK(count>0 && count<512);mpt_text_reject(raw);
        count=swprintf(raw,512u,L"%lsTOOLTIP:%ls,%ls %lsL; Nazwa%ls#!",FMT,rows[i].family,rows[i].key,FMT,RESET);
        CHECK(count>0 && count<512);mpt_text_reject(raw);
        count=swprintf(raw,512u,L"#TOOLTIP:%ls,%ls #L; Nazwa#!%ls",rows[i].family,rows[i].key,RESET);
        CHECK(count>0 && count<512);mpt_text_reject(raw);
        wmemset(long_key,L'a',96u);long_key[96]=0;
        count=swprintf(raw,512u,L"%lsTOOLTIP:%ls,%ls %lsL; Nazwa%ls%ls",FMT,rows[i].family,long_key,FMT,RESET,RESET);
        CHECK(count>0 && count<512);mpt_text_accept(raw,L"Nazwa");
        long_key[96]=L'a';long_key[97]=0;
        count=swprintf(raw,512u,L"%lsTOOLTIP:%ls,%ls %lsL; Nazwa%ls%ls",FMT,rows[i].family,long_key,FMT,RESET,RESET);
        CHECK(count>0 && count<512);mpt_text_reject(raw);
    }
    mpt_text_reject(FMT L"TOOLTIP:,synthetic_key " FMT L"L; Nazwa" RESET RESET);
}
int main(void) {
    mpt_character_name_styles();
    mpt_measured_content_names();
    mpt_static_content_templates();
    /* Romańska21 visible GetName wrappers; no tooltip body is fetched. */
    mpt_text_accept(FMT L"TOOLTIP:ADVANCE_DEFINITION,greek_group_the_spirit_of_resistance_advance " FMT L"L; Duch oporu" RESET RESET,L"Duch oporu");
    mpt_text_accept(FMT L"TOOLTIP:UNITTYPE,a_byzantine_cataphracts_5 " FMT L"L; Gwardziści katafrakci" RESET RESET,L"Gwardziści katafrakci");
    mpt_text_accept(FMT L"TOOLTIP:POLICY,byzantine_law " FMT L"L; Prawo bizantyjskie" RESET RESET,L"Prawo bizantyjskie");
    mpt_text_accept(FMT L"TOOLTIP:TOWN_RIGHTS_TYPE,scholai_literacy_rights " FMT L"L; Przywileje scholai" RESET RESET,L"Przywileje scholai");
    mpt_text_reject(FMT L"TOOLTIP:UNITTYPE,1invalid " FMT L"L; Nazwa" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:ADVANCE_DEFINITION,key " FMT L"L; Nazwa" RESET);
    /* Grec33080: actual Item801 Name and its already readable Type. Only
     * the exact public wrapper is admitted; keys and resets stay strict. */
    mpt_text_accept(FMT L"TOOLTIP:HEIRSELECTION,byzantine_succession " FMT L"L; Sukcesja bizantyjska" RESET RESET,L"Sukcesja bizantyjska");
    mpt_text_accept(FMT L"e; " FMT L"TOOLTIP:GAME_CONCEPT,heir_selection Porządek\x00A0" L"sukcesji" RESET RESET,L"Porządek\x00A0" L"sukcesji");
    mpt_text_accept(L"#TOOLTIP:HEIRSELECTION,byzantine_succession #L; Sukcesja bizantyjska#!#!",L"Sukcesja bizantyjska");
    mpt_text_accept(FMT L"TOOLTIP:HEIRSELECTION,byzantine_succession " FMT L"L; " FMT L"italic Sukcesja bizantyjska" RESET RESET RESET,L"Sukcesja bizantyjska");
    mpt_text_accept(L"#TOOLTIP:HEIRSELECTION,byzantine_succession #L; #italic Sukcesja bizantyjska#!#!#!",L"Sukcesja bizantyjska");
    mpt_text_reject(FMT L"TOOLTIP:HEIR_SELECTION,byzantine_succession " FMT L"L; Sukcesja bizantyjska" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:HEIRSELECTIONS,byzantine_succession " FMT L"L; Sukcesja bizantyjska" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:heirselection,byzantine_succession " FMT L"L; Sukcesja bizantyjska" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:HEIRSELECTION, " FMT L"L; Sukcesja bizantyjska" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:HEIRSELECTION,1byzantine_succession " FMT L"L; Sukcesja bizantyjska" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:HEIRSELECTION,Byzantine_succession " FMT L"L; Sukcesja bizantyjska" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:HEIRSELECTION,byzantine-succession " FMT L"L; Sukcesja bizantyjska" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:HEIRSELECTION,byzantine.succession " FMT L"L; Sukcesja bizantyjska" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:HEIRSELECTION,byzantine_succession " FMT L"L; " RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:HEIRSELECTION,byzantine_succession " FMT L"L; Sukcesja bizantyjska" RESET);
    mpt_text_reject(FMT L"TOOLTIP:HEIRSELECTION,byzantine_succession " FMT L"L; Sukcesja bizantyjska" RESET RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:HEIRSELECTION,byzantine_succession " FMT L"L; Sukcesja bizantyjska" RESET L"#!");
    mpt_text_reject(L"#TOOLTIP:HEIRSELECTION,byzantine_succession #L; Sukcesja bizantyjska#!" RESET);
    /* content-text-proof40164: both exact families in eight visible Item
     * Name TEXTs. The paired Type was already readable. No link activation
     * or tooltip body retrieval is introduced by allowing these headers. */
    static const struct {const WCHAR *raw,*plain;} content_names[]={
        {FMT L"TOOLTIP:COUNTRY_INTERACTION,demand_additional_tribute " FMT L"L; Żądanie dodatkowej daniny" RESET RESET,L"Żądanie dodatkowej daniny"},
        {FMT L"TOOLTIP:COUNTRY_INTERACTION,invite_settlers " FMT L"L; Zaproszenie osadników" RESET RESET,L"Zaproszenie osadników"},
        {FMT L"TOOLTIP:COUNTRY_INTERACTION,seize_location_from_subject " FMT L"L; Przejęcie terytorium" RESET RESET,L"Przejęcie terytorium"},
        {FMT L"TOOLTIP:COUNTRY_INTERACTION,start_war_in_colony " FMT L"L; Rozpoczęcie wojny w kolonii" RESET RESET,L"Rozpoczęcie wojny w kolonii"},
        {FMT L"TOOLTIP:COUNTRY_INTERACTION,subject_return_land " FMT L"L; Zwrot ziemi" RESET RESET,L"Zwrot ziemi"},
        {FMT L"TOOLTIP:GENERIC_ACTION,learn_from_foreigners " FMT L"L; Nauka od obcych" RESET RESET,L"Nauka od obcych"},
        {FMT L"TOOLTIP:GENERIC_ACTION,absorb_institutions " FMT L"L; Wchłonięcie instytucji" RESET RESET,L"Wchłonięcie instytucji"},
        {FMT L"TOOLTIP:GENERIC_ACTION,sponsor_the_reformation " FMT L"L; Sponsoruj reformację" RESET RESET,L"Sponsoruj reformację"}
    };
    for(unsigned i=0;i<sizeof(content_names)/sizeof(content_names[0]);++i)
        mpt_text_accept(content_names[i].raw,content_names[i].plain);
    mpt_text_accept(FMT L"e; " FMT L"TOOLTIP:GAME_CONCEPT,country_interaction Interakcja\x00A0" L"krajowa" RESET RESET,L"Interakcja\x00A0" L"krajowa");
    mpt_text_accept(FMT L"e; " FMT L"TOOLTIP:GAME_CONCEPT,action Działanie" RESET RESET,L"Działanie");
    mpt_text_reject(FMT L"TOOLTIP:COUNTRY_INTERACTION,1invalid " FMT L"L; Nazwa" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:COUNTRY_INTERACTION,Invalid " FMT L"L; Nazwa" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:GENERIC_ACTION, " FMT L"L; Nazwa" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:GENERIC_ACTION,key/action " FMT L"L; Nazwa" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:COUNTRY_INTERACTION,key " FMT L"L; Nazwa" RESET);
    mpt_text_reject(FMT L"TOOLTIP:GENERIC_ACTION,key " FMT L"L; Nazwa" RESET);
    mpt_text_reject(FMT L"TOOLTIP:COUNTRY_INTERACTION,key " FMT L"L; Nazwa" RESET L"#!");
    mpt_text_reject(FMT L"TOOLTIP:GENERIC_ACTION,key " FMT L"L; Nazwa" RESET L"#!");
    mpt_text_reject(FMT L"TOOLTIP:COUNTRY_INTERACTIONS,key " FMT L"L; Nazwa" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:GENERIC_ACTIONS,key " FMT L"L; Nazwa" RESET RESET);
    /* Exact visible payloads; metadata IDs never reach the output. */
    mpt_text_accept(L"Bizantyjskie Cesarstwo",L"Bizantyjskie Cesarstwo");
    mpt_text_accept(FMT L"TOOLTIP:CHARACTER,660 " FMT L"L; "
        FMT L"nickname Basileus" RESET L" " FMT L"character_name Andrónikos" RESET L" "
        FMT L"character_name III" RESET L" " FMT L"nickname " RESET FMT L"nickname " RESET RESET RESET,
        L"Basileus Andrónikos III ");
    mpt_text_accept(L" " FMT L"T; 40" RESET,L" 40");
    mpt_text_accept(FMT L"L; 87" RESET,L"87");
    mpt_text_accept(FMT L"TOOLTIP:COUNTRY_POPULATION,203 " FMT L"L; 1.216M" RESET RESET,L"1.216M");
    mpt_text_accept(FMT L"TOOLTIP:COUNTRY_TAX_BASE,203 " FMT L"L; 43.24" RESET RESET,L"43.24");
    mpt_text_accept(FMT L"L; 11,240" RESET,L"11,240");
    mpt_text_accept(FMT L"L; 13" RESET,L"13");
    mpt_text_accept(FMT L"TOOLTIP:ESTATE,203.crown_estate " FMT L"L; Bizantyjskie. korona" RESET RESET,
        L"Bizantyjskie. korona");
    mpt_text_accept(L"12.58% " ICON L"power!",L"12.58% Wpływy stanowe");
    mpt_text_accept(FMT L"e; " FMT L"TOOLTIP:GAME_CONCEPT,primary_culture Kultura podstawowa" RESET RESET,
        L"Kultura podstawowa");
    mpt_text_accept(FMT L"TOOLTIP:CULTURE,1161 " FMT L"L; Grec" RESET RESET,L"Grec");
    mpt_text_accept(FMT L"e; " FMT L"TOOLTIP:GAME_CONCEPT,primary_religion Religia podstawowa" RESET RESET,
        L"Religia podstawowa");
    mpt_text_accept(FMT L"TOOLTIP:RELIGION,18 " FMT L"L; Prawosławie" RESET RESET,L"Prawosławie");
    mpt_text_accept(FMT L"L; 66" RESET,L"66");
    mpt_text_accept(L"Premie krajowe",L"Premie krajowe");
    mpt_text_accept(L"69",L"69");
    static const WCHAR *const counts[]={L"11",L"13",L"11",L"1",L"3",L"73",L"2",L"8",L"1",L"1",L"11",L"5",L"2",L"1",L"1",L"4"};
    for(unsigned i=0;i<sizeof(counts)/sizeof(counts[0]);++i) {
        WCHAR text[32];int n=swprintf(text,32,FMT L"L; %ls" RESET,counts[i]);
        CHECK(n>0 && n<32);if(n>0 && n<32) mpt_text_accept(text,counts[i]);
    }
    /* Proven source form and ordinary text retain punctuation/paragraphs. */
    mpt_text_accept(L"#italic Opis, #W akapit#!.#!\r\nDrugi\twiersz. #12 C#",
        L"Opis, akapit.\r\nDrugi\twiersz. #12 C#");
    mpt_text_accept(FMT L"italic Opis" RESET,L"Opis");
    mpt_text_accept(FMT L"T Nazwa" RESET,L"Nazwa");
    mpt_text_accept(FMT L"TOOLTIP:GAME_CONCEPT,primary_culture " FMT L"TOOLTIP:CULTURE,1161 "
        FMT L"L; Grec" RESET RESET RESET,L"Grec");
    /* Opis20748: sześć typowanych odnośników, jawne L bez średnika,
     * widoczny tekst i końcówki poza wewnętrznym odnośnikiem pozostają. */
    mpt_text_accept(FMT L"L " FMT L"TOOLTIP:COUNTRY,203 " FMT L"L; Bizantyjskie" RESET RESET
        L"kie" RESET,L"Bizantyjskiekie");
    mpt_text_accept(FMT L"TOOLTIP:LOCATION,5872 " FMT L"L; Kōnstantinoúpolis" RESET RESET,L"Kōnstantinoúpolis");
    mpt_text_accept(FMT L"TOOLTIP:REGION,egypt_region " FMT L"L; Egipt" RESET RESET,L"Egipt");
    mpt_text_accept(FMT L"TOOLTIP:AREA,levant_area " FMT L"L; Lewant" RESET RESET,L"Lewant");
    mpt_text_accept(FMT L"TOOLTIP:GOVERNMENT_REFORM,theme_system " FMT L"L; Upadły system tem" RESET RESET,
        L"Upadły system tem");
    mpt_text_accept(FMT L"TOOLTIP:PROVINCE_DEFINITION,north_epirus_province " FMT L"L; Epir Północny" RESET RESET,
        L"Epir Północny");
    /* Zawartość20748: metadane klucza pominięte, jawny podpis zachowany. */
    mpt_text_accept(FMT L"TOOLTIP:CULTUREGROUP,greek_group " FMT L"L; Romańska" RESET RESET,L"Romańska");
    mpt_text_accept(FMT L"TOOLTIP:GOVTYPE,monarchy " FMT L"L; Monarchia" RESET RESET,L"Monarchia");
    mpt_text_accept(L"granice wyznaczały " FMT L"TOOLTIP:REGION,egypt_region " FMT L"L; Egipt" RESET RESET
        L" i " FMT L"TOOLTIP:AREA,levant_area " FMT L"L; Lewant" RESET RESET L".\n\nDynastia: "
        FMT L"TOOLTIP:CHARACTER,660 " FMT L"L; Andrónikos" RESET RESET L".",
        L"granice wyznaczały Egipt i Lewant.\n\nDynastia: Andrónikos.");
    /* Jedyny pomijany znak to dekoracja, której dokładna nazwa, typowany
     * rodzic, styl i jawna etykieta są potwierdzone w tym samym TEXT. */
    static const WCHAR nobles[]=FMT L"TOOLTIP:ESTATE,203.nobles_estate " FMT L"L; "
        ICON L"nobles_estate! Dynatoí" RESET RESET;
    mpt_text_accept(nobles,L"Dynatoí");
    mpt_text_accept(L"oraz " FMT L"TOOLTIP:ESTATE,203.nobles_estate " FMT L"L; "
        ICON L"nobles_estate! Dynatoí" RESET RESET L" potajemnie spiskują.",L"oraz Dynatoí potajemnie spiskują.");
    mpt_text_accept(FMT L"italic " FMT L"TOOLTIP:ESTATE,203.nobles_estate " FMT L"L; "
        ICON L"nobles_estate! Dynatoí" RESET RESET RESET,L"Dynatoí");
    WCHAR nobles_strict[512]={0};wcscpy(nobles_strict,nobles);
    CHECK(!mpp_plain_public_text_mode(nobles_strict,512,FALSE));CHECK(!nobles_strict[0]);
    wcscpy(nobles_strict,FMT L"TOOLTIP:COUNTRY,203 " FMT L"L; Bizantyjskie" RESET RESET);
    CHECK(mpp_plain_public_text_mode(nobles_strict,512,FALSE));CHECK(!wcscmp(nobles_strict,L"Bizantyjskie"));
    mpt_text_accept(FMT L"nickname " RESET L"Widoczna nazwa",L"Widoczna nazwa");
    mpt_text_accept(L"Znak \xD83D\xDE00 i italic.",L"Znak \xD83D\xDE00 i italic.");
    mpt_text_accept(ICON L"power! po " FMT L"L; wartości" RESET,L"Wpływy stanowe po wartości");
    mpt_text_accept(L"Przed " ICON L"power!" ICON L"power! po",L"Przed Wpływy stanoweWpływy stanowe po");
    /* Unknown controls, header types and semantic icons are never spoken. */
    mpt_text_reject(FMT L"X; ukryta kontrola" RESET);
    mpt_text_reject(FMT L"TOOLTIP:UNKNOWN,12 Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:COUNTRY,byz Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:COUNTRY,-1 Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:COUNTRY,4294967296 Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:LOCATION,constantinople Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:REGION,123 Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:AREA,levant/area Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:GOVERNMENT_REFORM,Theme_system Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:PROVINCE_DEFINITION, Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:CULTUREGROUP,1161 " FMT L"L; Romańska" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:GOVTYPE,1 " FMT L"L; Monarchia" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:CULTUREGROUP,greek_group " FMT L"L; Romańska" RESET);
    mpt_text_reject(FMT L"TOOLTIP:GOVTYPE,monarchy " FMT L"L; Monarchia" RESET);
    mpt_text_reject(FMT L"TOOLTIP:CULTUREGROUP,greek_group " FMT L"L; Romańska" RESET L"#!");
    mpt_text_reject(FMT L"TOOLTIP:GOVTYPE,monarchy " FMT L"L; Monarchia" RESET L"#!");
    mpt_text_reject(FMT L"TOOLTIP:COUNTRIES,203 Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:LOCATION,5872 Treść#!");
    mpt_text_reject(FMT L"L Treść");
    mpt_text_reject(FMT L"L Treść#!");
    mpt_text_reject(L"#L Niepotwierdzony źródłowy styl#!");
    mpt_text_reject(ICON L"manpower!");
    mpt_text_reject(ICON L"powerful!");
    mpt_text_reject(ICON L"power");
    /* Nie ma ogólnego omit-unknown-icons. Brak rodzica, własnej etykiety,
     * właściwej nazwy, pary resetów lub zgodnego stylu nadal daje odmowę. */
    mpt_text_reject(ICON L"nobles_estate! Dynatoí");
    mpt_text_reject(FMT L"L; " ICON L"nobles_estate! Dynatoí" RESET);
    mpt_text_reject(FMT L"TOOLTIP:ESTATE,203.nobles_estate " ICON L"nobles_estate! Dynatoí" RESET);
    mpt_text_reject(FMT L"TOOLTIP:ESTATE,203.crown_estate " FMT L"L; " ICON L"nobles_estate! Dynatoí" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:ESTATE,203.nobles_estatex " FMT L"L; " ICON L"nobles_estate! Dynatoí" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:ESTATE,203.nobles_estate " FMT L"L; " ICON L"manpower! Dynatoí" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:ESTATE,203.nobles_estate " FMT L"L; " ICON L"nobles_estateX! Dynatoí" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:ESTATE,203.nobles_estate " FMT L"L; " ICON L"nobles_estate! " RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:ESTATE,203.nobles_estate " FMT L"L; " ICON L"nobles_estate!   " RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:ESTATE,203.nobles_estate " FMT L"L; " ICON L"nobles_estate! \x00A0\x202F" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:ESTATE,203.nobles_estate " FMT L"L; " ICON L"nobles_estate!Dynatoí" RESET RESET);
    mpt_text_reject(FMT L"TOOLTIP:ESTATE,203.nobles_estate " FMT L"L; " ICON L"nobles_estate! Dynatoí" RESET);
    mpt_text_reject(FMT L"TOOLTIP:ESTATE,203.nobles_estate " FMT L"L; " ICON L"nobles_estate! Dynatoí" RESET L"#!");
    mpt_text_reject(FMT L"TOOLTIP:ESTATE,203.nobles_estate " FMT L"L; " ICON L"nobles_estate! "
        FMT L"nickname Dynatoí" RESET RESET RESET);
    mpt_text_reject(L"Początek\x0001koniec");
    mpt_text_reject(L"Początek\x007Fkoniec");
    mpt_text_reject(L"#unknown Treść#!");
    mpt_text_reject(L"#italic; Treść#!");
    mpt_text_reject(L"#italic");
    mpt_text_reject(L"#T");
    mpt_text_reject(FMT L"nickname; Treść" RESET);
    mpt_text_reject(FMT L"L;bez spacji" RESET);
    mpt_text_reject(FMT L"TOOLTIP:CHARACTER,660\tTreść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:CHARACTER, Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:CHARACTER,-1 Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:CHARACTER,4294967296 Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:CHARACTER,660.other Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:ESTATE,203. Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:ESTATE,crown_estate Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:ESTATE,203.crown.estate Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:GAME_CONCEPT,primary/culture Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:GAME_CONCEPT,Primary_culture Treść" RESET);
    mpt_text_reject(FMT L"TOOLTIP:CULTURE,1161");
    mpt_text_reject(FMT L"TOOLTIP:CULTURE,1161 Treść");
    mpt_text_reject(FMT L"L; Treść");
    mpt_text_reject(FMT L"L; Treść" RESET RESET);
    mpt_text_reject(RESET L"Treść");
    mpt_text_reject(FMT L"L; Treść#!");
    mpt_text_reject(L"#italic Treść" RESET);
    mpt_text_reject(FMT L"nickname " RESET);
    mpt_text_reject(L"");
    mpt_text_reject(L"\xD800");
    mpt_text_reject(L"\xDC00");
    mpt_text_reject(L"\xD800" L"x");
    mpt_text_reject(L"\xDC00\xD800");
    mpt_text_reject(FMT L"TOOLTIP:CHARACTER,\xD800 Treść" RESET);
    /* Deliberate capacity/canary checks: no read/write outside supplied cap. */
    struct {WCHAR before,text[8],after;} bounds={L'B',{L'a',L'b',L'c',L'd',L'e',L'f',L'g',L'h'},L'A'};
    CHECK(!mpp_plain_public_text(bounds.text,8));CHECK(!bounds.text[0]);
    CHECK(bounds.before==L'B' && bounds.after==L'A' && bounds.text[7]==L'h');
    bounds.text[0]=L'Q';CHECK(!mpp_plain_public_text(bounds.text,0));CHECK(bounds.text[0]==L'Q');
    CHECK(!mpp_plain_public_text(NULL,10));
    WCHAR one[1]={0};CHECK(!mpp_plain_public_text(one,1));CHECK(!one[0]);
    WCHAR icon_tight[15]=ICON L"power!";
    CHECK(mpp_plain_public_text(icon_tight,15));CHECK(!wcscmp(icon_tight,L"Wpływy stanowe"));
    WCHAR icon_short[14]=ICON L"power!";
    CHECK(!mpp_plain_public_text(icon_short,14));CHECK(!icon_short[0]);
    WCHAR pair_tight[3]={0xD83D,0xDE00,0};
    CHECK(mpp_plain_public_text(pair_tight,3));CHECK(pair_tight[0]==0xD83D && pair_tight[1]==0xDE00 && !pair_tight[2]);
    WCHAR pair_cut[3]={0xD83D,0xDE00,0};CHECK(!mpp_plain_public_text(pair_cut,2));CHECK(!pair_cut[0]);
    WCHAR depth_text[512]={0};unsigned used=0;
    for(unsigned i=0;i<MPP_PUBLIC_STYLE_DEPTH;++i) {
        depth_text[used++]=0x15;depth_text[used++]=L'L';depth_text[used++]=L';';depth_text[used++]=L' ';
    }
    depth_text[used++]=L'X';
    for(unsigned i=0;i<MPP_PUBLIC_STYLE_DEPTH;++i) {depth_text[used++]=0x15;depth_text[used++]=L'!';}
    CHECK(mpp_plain_public_text(depth_text,512));CHECK(!wcscmp(depth_text,L"X"));
    used=0;
    for(unsigned i=0;i<MPP_PUBLIC_STYLE_DEPTH+1u;++i) {
        depth_text[used++]=0x15;depth_text[used++]=L'L';depth_text[used++]=L';';depth_text[used++]=L' ';
    }
    depth_text[used++]=L'X';
    for(unsigned i=0;i<MPP_PUBLIC_STYLE_DEPTH+1u;++i) {depth_text[used++]=0x15;depth_text[used++]=L'!';}
    depth_text[used]=0;CHECK(!mpp_plain_public_text(depth_text,512));CHECK(!depth_text[0]);
    WCHAR large[MPP_PUBLIC_TEXT_LIMIT+1u];
    for(unsigned i=0;i<MPP_PUBLIC_TEXT_LIMIT-1u;++i) large[i]=L'X';
    large[MPP_PUBLIC_TEXT_LIMIT-1u]=0;large[MPP_PUBLIC_TEXT_LIMIT]=L'Z';
    CHECK(mpp_plain_public_text(large,MPP_PUBLIC_TEXT_LIMIT));CHECK(large[MPP_PUBLIC_TEXT_LIMIT]==L'Z');
    CHECK(!mpp_plain_public_text(large,MPP_PUBLIC_TEXT_LIMIT+1u));CHECK(!large[0]);
    printf("map_country_public_text_selftest: %u passed, %u failed\n",passed,failed);
    return failed?1:0;
}

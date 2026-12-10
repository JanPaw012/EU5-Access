#ifndef EU5ACCESS_MAP_RULES_PRESET_ADMISSION
#define EU5ACCESS_MAP_RULES_PRESET_ADMISSION
/* BUSY is an unfinished pure read. POSTED and every hard refusal are
 * terminal for the physical key; neither permits a second native request. */
enum {MRW_ADMIT_REFUSED=0,MRW_ADMIT_POSTED,MRW_ADMIT_BUSY};
enum {MRW_ADMIT_ARGUMENT=1,MRW_ADMIT_STORAGE,MRW_ADMIT_SOURCE,
    MRW_ADMIT_IDENTITY,MRW_ADMIT_BINDING,MRW_ADMIT_SURFACE,
    MRW_ADMIT_ROOTS,MRW_ADMIT_POST,MRW_ADMIT_DONE,MRW_ADMIT_INTENT};
typedef BOOL (*MrwAdmissionCurrent)(void *);
#endif

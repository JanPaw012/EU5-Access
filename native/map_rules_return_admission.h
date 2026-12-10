#ifndef EU5ACCESS_MAP_RULES_RETURN_ADMISSION
#define EU5ACCESS_MAP_RULES_RETURN_ADMISSION
/* BUSY belongs exclusively to a pure preparation. POSTED/REFUSED consume
 * the intent; neither is permission to retry a native operation. */
enum {MGR_ADMIT_REFUSED,MGR_ADMIT_POSTED,MGR_ADMIT_BUSY};
#define MGR_RETURN_READ_MS 300u
#endif

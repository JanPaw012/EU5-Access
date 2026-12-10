#ifndef EU5ACCESS_COMPAT_C0DB_PROFILE_H
#define EU5ACCESS_COMPAT_C0DB_PROFILE_H
/* Compile-time extraction of the admitted C0DB contract, 2026-11-11.
 * This is not a runtime profile selector and does not admit any new EXE.
 * Scope: six base classes, the root table, public Textbox field and EXE hash.
 * Remaining old-module literals have deliberately not been generalized.
 * Exact source substitutions and their prior bytes are recorded in
 * tools/compat_20261111/c0db_profile_substitutions.json.
 */
#define C0DB_BUTTON_VTABLE_RVA 0x631BF20u
#define C0DB_TEXT_VTABLE_RVA 0x630BC60u
#define C0DB_WINDOW_VTABLE_RVA 0x6565C10u
#define C0DB_WIDGET_VTABLE_RVA 0x6566B50u
#define C0DB_UBER_WIDGET_VTABLE_RVA 0x6315CE8u
#define C0DB_TESTER_ROW_VTABLE_RVA 0x630F7E0u
#define C0DB_GUI_ROOT_TABLE_RVA 0x75DE0A8u
#define C0DB_TEXTBOX_APPLIED_TEXT_OFFSET 0x3C8u
#define C0DB_EXE_SHA256_HEX "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
#define C0DB_EXE_SHA256_BYTES { \
    0xc0,0xdb,0x88,0x8d,0xa5,0xe1,0x32,0xcd,0x6a,0xb5,0x0c,0x2c,0x53,0x1c,0x7c,0xae, \
    0x41,0x94,0x88,0xbe,0xa0,0x05,0x4c,0xf8,0xac,0x34,0x86,0x16,0x33,0x26,0x83,0xef }
#endif /* EU5ACCESS_COMPAT_C0DB_PROFILE_H */
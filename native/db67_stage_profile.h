#ifndef EU5ACCESS_DB67_STAGE_PROFILE_H
#define EU5ACCESS_DB67_STAGE_PROFILE_H
#if !defined(EU5ACCESS_READONLY_RESEARCH) || !defined(EU5ACCESS_DB67_STAGE_CORE)
#error Stage profile requires the isolated DB67 Core translation unit
#endif
#ifdef EU5ACCESS_COMPAT_C0DB_PROFILE_H
#error Stage profile must precede the historical Core include
#endif
#include "compat_db67_profile.h"
/* This alternative TU has its own exact-DB67 gate, worker and actor. The
 * ordinary C0DB Core/profile retain their existing admission and receivers. */
#define EU5ACCESS_COMPAT_C0DB_PROFILE_H
#define C0DB_BUTTON_VTABLE_RVA DB67_VT_BUTTON_RVA
#define C0DB_TEXT_VTABLE_RVA DB67_VT_TEXT_RVA
#define C0DB_WINDOW_VTABLE_RVA DB67_VT_WINDOW_RVA
#define C0DB_WIDGET_VTABLE_RVA DB67_VT_WIDGET_RVA
#define C0DB_UBER_WIDGET_VTABLE_RVA DB67_VT_UBER_WIDGET_RVA
#define C0DB_TESTER_ROW_VTABLE_RVA DB67_VT_HBOX_RVA
#define C0DB_GUI_ROOT_TABLE_RVA DB67_ROOT_TABLE_RVA
#define C0DB_TEXTBOX_APPLIED_TEXT_OFFSET DB67_TEXT_STRING_HEADER_OFFSET
#define C0DB_EXE_SHA256_HEX DB67_EXE_SHA256_HEX
#define C0DB_EXE_SHA256_BYTES DB67_EXE_SHA256_BYTES
#define DB_CORE_BUILD "DB67-stage-tester-v2-20261112"
#endif
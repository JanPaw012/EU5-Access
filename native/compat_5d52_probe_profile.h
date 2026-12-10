#ifndef EU5ACCESS_COMPAT_5D52_PROBE_PROFILE_H
#define EU5ACCESS_COMPAT_5D52_PROBE_PROFILE_H

/* Probe profile for 5D52. DB67 names describe the reused probe ABI.
 * The bounded live reader validated these fields. This header can be
 * selected by the research probes or the isolated public read-only Core. */
#if !defined(EU5_COMPAT_5D52_RESEARCH) && !defined(EU5ACCESS_5D52_READ_CORE)
#error The 5D52 read profile may not be used by a game actor
#endif

#define DB67_PROFILE_ID "5d52-frontend-metadata-20261202"
#define DB67_EXE_SHA256_BYTES { \
    0x5D,0x52,0xD6,0x32,0x9A,0x34,0xD3,0x97, \
    0x85,0x33,0xBE,0x74,0x92,0x88,0x2A,0x80, \
    0x7A,0x92,0xAA,0x96,0x4E,0x25,0xD9,0x4E, \
    0x99,0x1B,0x32,0x33,0x86,0x5C,0x4B,0xDE }
#define DB67_PE_MACHINE 0x8664u
#define DB67_PE_OPTIONAL_MAGIC 0x20Bu
#define DB67_SIZE_OF_IMAGE 274423808u
#define DB67_FILE_SIZE 272438392u
#define DB67_COFF_TIMESTAMP 1794598848u

#define DB67_VT_WIDGET_RVA 0xCF174E8u
#define DB67_VT_BUTTON_RVA 0xCD404A8u
#define DB67_VT_TEXT_RVA 0xCD41B58u
#define DB67_VT_UBER_WIDGET_RVA 0xCD3DBB8u
#define DB67_VT_HBOX_RVA 0xCD3EE68u
#define DB67_VT_VBOX_RVA 0xCD3F768u
#define DB67_VT_SCROLL_RVA 0xCD424A8u

/* 5AF4404 names the manager. Resolver, registerer and writer corroborate
 * its +18 records, a 16-slot bound, a 16-byte stride and occupied +8. */
#define DB67_ROOT_TABLE_RVA 0xFBD87E8u
#define DB67_ROOT_SLOTS 16u
#define DB67_ROOT_RECORD_BYTES 0x10u
#define DB67_ROOT_POINTER_OFFSET 0u
#define DB67_ROOT_OCCUPIED_OFFSET 8u
#define DB67_CONTEXT_ROOT_OFFSET 0xD8u
#define DB67_WIDGET_FLAGS_OFFSET 0xD8u
#define DB67_WIDGET_CONTEXT_OFFSET 0xE0u
#define DB67_WIDGET_PARENT_OFFSET 0xF0u
#define DB67_WIDGET_CHILDREN_OFFSET 0xF8u
#define DB67_WIDGET_CHILD_CAPACITY_OFFSET 0x100u
#define DB67_WIDGET_CHILD_COUNT_OFFSET 0x104u
#define DB67_WIDGET_NAME_OFFSET 0x198u
#define DB67_TEXT_STRING_HEADER_OFFSET 0x3C0u
#define DB67_BUTTON_CAPTION_OFFSET 0x900u

#endif

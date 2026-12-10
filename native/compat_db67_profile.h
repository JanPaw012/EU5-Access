#ifndef EU5ACCESS_COMPAT_DB67_PROFILE_H
#define EU5ACCESS_COMPAT_DB67_PROFILE_H
/* Research-only contract for Steam build26377361, 2026-11-11.
 * NOT an admission of this EXE to EU5AccessCore. No production source includes
 * this header. Values below have static evidence only; runtime is unconfirmed.
 * Do not substitute old-profile values when a DB67_HAVE_* flag is zero.
 * This header supplies metadata to a separate bounded read-only probe. It does
 * not authorize game calls, injection, memory writes or full string payloads.
 *
 * Provenance:
 * - build/reports/compat-pe-20261111.json: exact PE hash/size and primary RTTI.
 * - build/reports/compat-ghidra-compat-db67-20261111-020704-f4ff224db16d4092a0af7176580f9163.json:
 *   GuiLayerCreate5B94AE0 and ButtonPrimaryEventA0B7AD0, targeted Ghidra.
 * - Targeted x64 instructions + Ghidra, mcp_server agent 2026-11-11:
 *   Textbox slot258 getter53E9580 -> this+3C0;
 *   Button slotE0 getterA0B8D90 -> *(this+900).
 * - build/reports/compat-layout-20261111.json: instruction witnesses for the
 *   registry and fields; Scroll RTTI is in compat-pe-20261111.json.
 * Function RVAs in comments describe evidence, never callable probe targets.
 */
#define DB67_PROFILE_ID "db67-research-static-20261111-v1"
#define DB67_PROFILE_SCHEMA 1u
#define DB67_PRODUCTION_ADMISSION 0u
#define DB67_RUNTIME_CONFIRMED 0u
#define DB67_EXE_SHA256_HEX "DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33"
#define DB67_EXE_SHA256_BYTES { \
    0xDB,0x67,0xAC,0xCA,0xC6,0x7A,0xD6,0x07, \
    0xAD,0xD2,0x08,0x61,0xE4,0x16,0xC1,0x74, \
    0xF0,0x71,0x92,0x64,0x58,0x31,0x18,0x2F, \
    0x6D,0xD9,0x6B,0x2F,0x46,0xFB,0xCB,0x33 }
#define DB67_STEAM_BUILD_ID 26377361u
#define DB67_PE_MACHINE 0x8664u
#define DB67_PE_OPTIONAL_MAGIC 0x20Bu
#define DB67_SIZE_OF_IMAGE 0x10562000u
#define DB67_FILE_SIZE 272090232u
#define DB67_COFF_TIMESTAMP 1793609080u

/* Exact primary RTTI: one descriptor and one object-offset0 table per class.
 * GUI widgets and their model/controller classes are distinct identities. */
#define DB67_VT_WIDGET_RVA 0xCECD488u       /* CPdxGuiWidget */
#define DB67_VT_WINDOW_RVA 0xCECDD28u       /* CPdxGuiWindow */
#define DB67_VT_BUTTON_RVA 0xCCF7358u       /* CPdxGuiUberButton */
#define DB67_VT_TEXT_RVA 0xCCF8A08u         /* CPdxGuiUberTextbox */
#define DB67_VT_UBER_WIDGET_RVA 0xCCF4A68u  /* CPdxGuiUberWidget<CPdxGuiWidget> */
#define DB67_VT_HBOX_RVA 0xCCF5D18u         /* CPdxGuiUberHBoxLayout */
#define DB67_VT_VBOX_RVA 0xCCF6618u         /* CPdxGuiUberVBoxLayout */
#define DB67_VT_SCROLL_RVA 0xCCF9358u       /* CPdxGuiUberScrollArea */
#define DB67_VT_BUTTON_BASE_RVA 0xCFCC198u  /* CPdxGuiButtonBase */
#define DB67_VT_TEXT_BASE_RVA 0xCABDCA8u    /* CPdxGuiTextbox */
#define DB67_VT_SCROLL_BASE_RVA 0xCABC908u  /* CPdxGuiScrollArea */
#define DB67_VT_UBER_TEXT_WIDGET_RVA 0xCCF8D88u /* CPdxGuiUberWidget<CPdxGuiTextbox> */
#define DB67_VT_UBER_SCROLL_WIDGET_RVA 0xCCF9668u /* CPdxGuiUberWidget<CPdxGuiScrollArea> */

/* Targeted static owner/link evidence. D8 is a flags field, NOT a stand-alone
 * current-visibility contract. Child limits are probe policy, not game layout. */
#define DB67_CONTEXT_ROOT_OFFSET 0xD8u
#define DB67_CONTEXT_TOOLTIP_ROOT_OFFSET 0xE0u
#define DB67_WIDGET_FLAGS_OFFSET 0xD8u
#define DB67_WIDGET_CONTEXT_OFFSET 0xE0u
#define DB67_WIDGET_PARENT_OFFSET 0xF0u
#define DB67_WIDGET_CHILDREN_OFFSET 0xF8u
#define DB67_WIDGET_CHILD_CAPACITY_OFFSET 0x100u
#define DB67_WIDGET_CHILD_COUNT_OFFSET 0x104u
#define DB67_WIDGET_NAME_OFFSET 0x198u

/* Only the public field locations are statically established here. Reading
 * a 16-byte header does not confirm the old PdxString decoding/ownership rules.
 * Button+900 is a caption candidate; the live exact type and reciprocal child
 * relation must still be confirmed. HAVE means a field location, not a binder. */
#define DB67_HAVE_TEXT_STRING_HEADER_OFFSET 1u
#define DB67_TEXT_STRING_HEADER_OFFSET 0x3C0u
#define DB67_TEXT_STRING_HEADER_BYTES 16u
#define DB67_STRING_LAYOUT_RUNTIME_CONFIRMED 0u
#define DB67_HAVE_BUTTON_CAPTION_OFFSET 1u
#define DB67_BUTTON_CAPTION_OFFSET 0x900u

/* Registry: targeted instruction evidence, mcp_server2026-11-11; runtime0.
 * LEA manager witnesses6AC333,6AC859,B0A7C5,5ABD644 -> resolver5ABD660;
 * registerer5B01100 writes manager+18+index*10hex and occupied byte+8;
 * wrapper5B00F20 checks index<16. Ghidra independently corroborates this in
 * compat-ghidra-compat-db67-20261111-021315-8420513ffe0f4189b589c5aaeee362e4.json.
 * The probe reads records; it never invokes these functions. FB8F768 is a
 * different definition list and MUST NOT be treated as this context registry. */
#define DB67_HAVE_ROOT_REGISTRY 1u
#define DB67_ROOT_REGISTRY_MANAGER_RVA 0xFB86310u
#define DB67_ROOT_TABLE_RVA 0xFB86328u
#define DB67_ROOT_TABLE_OFFSET 0x18u
#define DB67_ROOT_SLOTS 16u
#define DB67_ROOT_RECORD_BYTES 0x10u
#define DB67_ROOT_POINTER_OFFSET 0u
#define DB67_ROOT_OCCUPIED_OFFSET 8u
#define DB67_ROOT_REGISTRY_RUNTIME_CONFIRMED 0u

#endif /* EU5ACCESS_COMPAT_DB67_PROFILE_H */
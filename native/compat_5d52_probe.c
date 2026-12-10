/* Keep 5D52 probe admission separate from production and from DB67. */
#define EU5_COMPAT_5D52_RESEARCH
#define EU5_COMPAT_PROFILE_HEADER "compat_5d52_probe_profile.h"
#define EU5_COMPAT_REPORT_KIND "EU55D52MetadataProbe"
#include "compat_db67_probe.c"

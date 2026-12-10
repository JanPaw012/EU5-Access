/* Focused synthetic test for the bounded GUI-root snapshot. No game or NVDA. */
#include "eu5access_inprocess.c"
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); exit(1); \
} } while (0)
#include "pdx_string_fixture.inc"
#include "gui_root_discovery_selftest.inc"

int main(void) {
    test_gui_root_discovery();
    printf("PASS: %u narrow GUI-root checks; no EU5 or NVDA.\n", checks);
    return 0;
}

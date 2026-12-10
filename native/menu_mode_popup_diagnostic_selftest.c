/* Standalone entrypoint for the shared actual-sampler fixtures. */
#include "../tools/menu_popup_diagnostic_fixtures.inc"
int main(void) {
    unsigned failures=0u,checks=mpd_fixture_run(&failures);
    printf("menu_mode_popup_diagnostic_selftest: %u/%u passed\n",checks-failures,checks);
    return failures?1:0;
}
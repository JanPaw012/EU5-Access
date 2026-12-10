#ifndef EU5ACCESS_TOOLTIP_KEY_POLICY
#define EU5ACCESS_TOOLTIP_KEY_POLICY
/* Pure policy for the physical Alt+T chord. The LL hook supplies a recent
 * worker snapshot; it never follows GUI/profile pointers or calls the game.
 * This header owns only T, never an Alt/modifier, nor any NVDA/system key. */
#include <stdint.h>

enum { TT_KEY_BINDINGS_UNKNOWN, TT_KEY_BINDINGS_FREE, TT_KEY_BINDINGS_CONFLICT };
enum { TT_KEY_PASS, TT_KEY_CONSUME, TT_KEY_REQUEST };
enum { TT_ALT_UNKNOWN, TT_ALT_DOWN, TT_ALT_RELEASED };
#define TT_KEY_VK_T 0x54u
#define TT_KEY_READY_MS 300u

typedef struct TtKeyGate {
    unsigned ready, source_ready, bindings;
    uint32_t tick, generation;
    uintptr_t window, source_cookie;
} TtKeyGate;
typedef struct TtKeyState { unsigned held, owned; } TtKeyState;
typedef struct TtKeyModifiers {
    unsigned left_alt, right_alt, control, shift, reserved;
} TtKeyModifiers;

/* reserved includes Win, Insert and Caps Lock held as a screen-reader
 * prefix. Reject RAlt even without the synthetic Ctrl used by AltGr. */
static int tt_key_allowed(const TtKeyGate *gate,uintptr_t window,unsigned foreground,
                          uint32_t now,uint32_t generation,unsigned paused,
                          const TtKeyModifiers *modifiers) {
    return gate && modifiers && gate->ready && gate->source_ready &&
        gate->bindings==TT_KEY_BINDINGS_FREE && gate->window && gate->source_cookie &&
        foreground && window==gate->window && generation==gate->generation && !paused &&
        now-gate->tick<TT_KEY_READY_MS && modifiers->left_alt==TT_ALT_DOWN && !modifiers->right_alt &&
        !modifiers->control && !modifiers->shift && !modifiers->reserved;
}

/* Seed once when installing the hook. A pre-existing held T cannot become
 * a fresh chord merely because Alt or a new GUI context arrived later. */
static void tt_key_seed(TtKeyState *state,unsigned physically_down) {
    if(state) {state->held=physically_down!=0;state->owned=0;}
}

/* Call for every T event, including an unready/foreign context. Synthetic
 * events neither create nor release ownership. After an accepted down the
 * real repeats/up remain owned even after Alt release, pause or focus loss.
 * A caller must queue TT_KEY_REQUEST exactly once (or fail the request),
 * retaining the gate/source cookie for fresh worker validation. */
static int tt_key_event(TtKeyState *state,unsigned key,unsigned down,unsigned up,
                        unsigned injected,unsigned allowed) {
    if(!state || key!=TT_KEY_VK_T || down==up || injected) return TT_KEY_PASS;
    if(up) {
        unsigned consume=state->owned;
        state->held=state->owned=0;
        return consume?TT_KEY_CONSUME:TT_KEY_PASS;
    }
    if(state->held) return state->owned?TT_KEY_CONSUME:TT_KEY_PASS;
    state->held=1;
    if(!allowed) return TT_KEY_PASS;
    state->owned=1;
    return TT_KEY_REQUEST;
}
#endif

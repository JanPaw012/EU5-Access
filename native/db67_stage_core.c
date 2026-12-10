/* Isolated DB67 stage Core: public menu reads and explicit Credits open/back.
 * READONLY_RESEARCH removes the historical AutoRun and diagnostic worker.
 * The stage never starts the old input_thread, keyboard_proc, post_activation,
 * activation_message_proc or any other window/game controller. */
#define EU5ACCESS_READONLY_RESEARCH
#define EU5ACCESS_DB67_STAGE_CORE
#include "db67_stage_profile.h"
#include "eu5access_inprocess.c"
#include "db67_stage.h"
#include "db67_stage_reader.inc"
#include "db67_tester_reader.inc"
#include "db67_stage_actor.inc"
#include "db67_stage_keyhook.inc"
#include "db67_credits_content.inc"
#include "db67_menu_extras.inc"
#include "db67_stage_worker.inc"
#include "db67_tester_control.inc"

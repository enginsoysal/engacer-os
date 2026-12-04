/* Reuse the native keyboard caller after checking a previously empty message queue. */
#define entry chord_entry
#include "chords146_native.c"
#undef entry

void entry(void){
    check(GetKeyState(0x11)==0,"new queue observed Control before receiving input");
    say("M1413_PRIVATE_KEY_QUEUE_PASS\n");
    chord_entry();
}

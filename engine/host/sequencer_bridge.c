/* Compiles the firmware's sequencer.c (it is not compiled on its own) and exposes the
   per-track step position, which is static there. */
#include "../firmware/Src/Soundengine/Sequencer/sequencer.c"

int8_t lexy_seq_step(uint8_t track) { return track < NUM_TRACKS ? seq_stepIndex[track] : -1; }

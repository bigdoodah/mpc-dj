#ifndef VS_SCRATCH_MIDI_H
#define VS_SCRATCH_MIDI_H
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#define VS_MIDI_Q 1024u
#define VS_RELEASE_SLOTS 5u /* flick pair + fader + lift + A13 up */
/* CC109: 0 and 127 remain grab snapshots. Standalone transport edges
 * alternate on one lane without depending on a grab or a second CC. */
enum { VS_MOTOR_STOP=1, VS_MOTOR_PLAY=126 };
enum {
    /* The pitch slider travels separately from the motor and scratch rate.
       CC8 remains free for legacy inputs and the optional Numark mapping. */
    VS_CC_PITCH_HI=26,VS_CC_PITCH_LO=58,
    VS_CC_START_HI=102,VS_CC_START_LO,VS_CC_RATE_HI,VS_CC_RATE_LO,
    VS_CC_LIFT_HI,VS_CC_LIFT_LO,VS_CC_GRAB,VS_CC_MOTOR,VS_CC_FADER,
    VS_CC_PLAY,VS_CC_STOP,VS_CC_CUE,VS_CC_HOT1,VS_CC_HOT2,VS_CC_HOT3,VS_CC_HOT4,
    VS_CC_HOT5=90,VS_CC_HOT6,VS_CC_HOT7,VS_CC_HOT8
};
typedef struct {
    pthread_t worker;
    _Atomic unsigned head, tail;
    _Atomic int stop, ready, overflow;
    int started;
    uint8_t queue[VS_MIDI_Q][2];
} VSMidiOut;
void vs_midi_start(VSMidiOut*);
void vs_midi_stop(VSMidiOut*);
/* Producers are serialized by the existing VST control mutex. */
int vs_midi_out(VSMidiOut*,const uint8_t*,unsigned);
#endif

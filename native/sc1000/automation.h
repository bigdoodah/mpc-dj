/* Appended VST2 automation lanes. IDs 0..155 remain unchanged. */
#ifndef VS_SCRATCH_AUTOMATION_H
#define VS_SCRATCH_AUTOMATION_H
#define VS_AUTO_FIRST 156
enum { VS_AUTO_START, VS_AUTO_MOTOR, VS_AUTO_RATE, VS_AUTO_LIFT,
       VS_AUTO_FADER, VS_AUTO_GRAB, VS_AUTO_COUNT };
#define VS_AUTO_BIT(k) (1u<<(k))
typedef struct {
    unsigned long long grab;
    int held,motor,carry;
    double start,rate,lift,fader;
} VSScratchState;
void vs_auto_state(const void*,VSScratchState*);
void vs_auto_apply(void*,const float [VS_AUTO_COUNT],unsigned);
#endif

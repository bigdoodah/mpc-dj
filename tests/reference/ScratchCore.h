#ifndef SCRATCH_CORE_H
#define SCRATCH_CORE_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct SLCore SLCore;
/* Source is copied. PCM is noninterleaved stereo; right may equal left. */
SLCore *sl_create(const float *left, const float *right, uint32_t frames,
                  double source_rate, double output_rate);
void sl_destroy(SLCore *core);
/* Only one UI/control producer. sl_render is the sole audio consumer. */
void sl_set_bpm(SLCore *, float);
void sl_set_fader(SLCore *, float open);
void sl_set_cut_pattern(SLCore *, int pattern);
void sl_set_rpm(SLCore *, int rpm);
void sl_touch_begin(SLCore *);
void sl_touch_travel(SLCore *, float turns);
void sl_touch_end(SLCore *);
void sl_motor(SLCore *, int on);
void sl_stop(SLCore *);
void sl_cue(SLCore *, float position);
void sl_pad(SLCore *, int pad, int one_shot);
void sl_pad_off(SLCore *, int pad);
float sl_position(const SLCore *);
float sl_rotation(const SLCore *);
void sl_render(SLCore *, float *left, float *right, uint32_t frames);
#ifdef __cplusplus
}
#endif
#endif

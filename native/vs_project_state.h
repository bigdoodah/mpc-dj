/* Versioned project snapshot: small references, NOT embedded audio.
 * State paths are device-local; Pack Bank copies sources into a portable
 * bank directory that must be copied with the project if moved. */
#ifndef VINYL_SCRATCH_G2_PROJECT_STATE_H
#define VINYL_SCRATCH_G2_PROJECT_STATE_H
#include <stdint.h>
#define VS_SLOTS 8
#define VS_SOURCE_PATH_MAX 4096
#include "five_types.h"
#define VS_SNAPSHOT_VERSION 11u
#define VS_SNAPSHOT_MAGIC 0x32475356u  /* VSG2 on little-endian machines */
#define VS_CONTROL_SLOTS 16

typedef struct {
    uint32_t magic, version, bytes, checksum;
    uint32_t bank;      /* 0=no bank, 1..16=bank backup */
    float controls[VS_CONTROL_SLOTS]; /* stable list, see vst2 bridge */
    char paths[VS_SLOTS][VS_SOURCE_PATH_MAX];
    uint32_t cue_bits[VS_SLOTS]; /* bit 0 main cue, bits 1..8 hot cues */
    double cue_frames[VS_SLOTS][5]; /* sample-frame positions at 44.1k */
    uint8_t bank_a_note[16]; /* physical A01..A16 note numbers (0..127) */
    uint8_t bank_a_custom;
    uint8_t reserved_midi[7]; /* v5: [0]=CUT override enabled, [1]=CUT note 0..127. [2..6] optional strip marker, mode, channel, bottom, top. */
    double extra_cue_frames[VS_SLOTS][4]; /* v6 append: hot cues 5–8 */
    uint8_t bank_b_note[16], bank_b_custom, bank_b_reserved[7];
    uint8_t extra[2][16],enabled[2],reserved_cd[6];
    uint8_t ef[2][16],ef_enabled[2],reserved_ef[6];
    /* v10: separate per-cue sources, never packed into the eight record slots. */
    char cue_paths[8][VS_SOURCE_PATH_MAX];
    double linked_marks[8][2];
    uint8_t linked_bits[8], bypass, pad10[7];
    Mix mix;
} vs_project_snapshot;
/* Exact v0.3.2 project chunk, before Bank A MIDI Learn was appended. */
typedef struct {
    uint32_t magic, version, bytes, checksum;
    uint32_t bank;
    float controls[VS_CONTROL_SLOTS];
    char paths[VS_SLOTS][VS_SOURCE_PATH_MAX];
    uint32_t cue_bits[VS_SLOTS];
    double cue_frames[VS_SLOTS][5];
} vs_project_snapshot_v3;
/* Exact 0.2.6 layout for backwards-compatible project loading. */
typedef struct {
    uint32_t magic,version,bytes,checksum;
    uint32_t bank;
    float controls[VS_CONTROL_SLOTS];
    char paths[VS_SLOTS][VS_SOURCE_PATH_MAX];
} vs_project_snapshot_v1;
/* Defined by native engine, not by the upstream engine ABI. */
void vs_snapshot_sources(void *deck, vs_project_snapshot *snapshot);
void vs_restore_sources(void *deck, const vs_project_snapshot *snapshot);
#endif

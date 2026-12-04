/* Vinyl Scratch G2: sandboxed, asynchronous MPC-native file browser.
 * Filesystem work and audio decoding happen on a worker thread, never render(). */
#ifndef VS_BROWSER_H
#define VS_BROWSER_H
#include <stddef.h>
typedef struct vs_browser vs_browser_t;
typedef int (*vs_browser_load_fn)(void *context, int slot, const char *absolute_path);
vs_browser_t *vs_browser_create(const char *sample_directory, vs_browser_load_fn load_fn, void *context);
void vs_browser_destroy(vs_browser_t *b);
/* Nonblocking page navigation/selection. Returns 1 if the key belongs to the browser. */
int vs_browser_set(vs_browser_t *b, const char *key, const char *value, int active_sample_slot);
/* Returns length of output for recognized readout, or 0 if unknown. */
int vs_browser_get(vs_browser_t *b, const char *key, char *output, int len);

/* Bank and project-recall operations are asynchronous: only the browser's
 * worker thread does filesystem I/O and audio decoding. */
typedef void (*vs_browser_sources_fn)(void *context, char paths[8][4096]);
void vs_browser_set_sources_callback(vs_browser_t *b, vs_browser_sources_fn fn);
void vs_browser_save_bank(vs_browser_t *b, int bank);
void vs_browser_load_bank(vs_browser_t *b, int bank);
void vs_browser_restore_slot(vs_browser_t *b, int slot, const char *path, int fallback_bank);

#endif /* VS_BROWSER_H */

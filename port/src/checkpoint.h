#ifndef HOCUS_CHECKPOINT_H
#define HOCUS_CHECKPOINT_H

/* One checkpoint, independent from the original level-start save slots. */
void checkpoint_capture(void);
const char *checkpoint_write(void);  /* NULL on success, otherwise a message */
void checkpoint_discard_capture(void);
const char *checkpoint_queue(void);  /* validates the file before changing any game state */
int checkpoint_select_level(void);
void checkpoint_apply(void);
void checkpoint_discard_pending(void);

#endif

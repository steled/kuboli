#ifndef SAVE_SAMPLE_H
#define SAVE_SAMPLE_H

#include "save.h"

/* The sample save game frozen for every shipped version (ADR 0021): fixed values in every field,
 * no PIN, no data from a real device. Generated with tools/gen_save.c, checked by test_save.c. */
void save_sample(save_data_t *d);

#endif

/* Automatic checks of the simulator's tests (ADR 0019). */
#ifndef SIM_CHECK_H
#define SIM_CHECK_H

/* What every screenshot must hold: nothing visible is cut off by its parent or the screen,
 * no text covers other text, no button covers another. */
void sim_check_screen(const char *shot);

/* At the end of every test. */
void sim_check_end(void);

#endif

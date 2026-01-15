/*
 * etc_wrapper.c
 * Wrapper to avoid naming conflicts with standard library
 */

#include <stdint.h>

/* Forward declare the actual player rewind function */
extern void rewind(int8_t subsong);

/* Wrapper with different name */
void player_rewind(int8_t subsong) {
    rewind(subsong);
}

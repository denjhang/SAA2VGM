/* Debug tool to analyze Electron.cop register writes */
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "etc_wrapper.h"

#define ANALYZE_FRAMES 500  /* First 10 seconds at 50Hz */

static uint32_t frame_count = 0;
static FILE *debug_log = NULL;

void soundstar_write(const uint8_t reg, const uint8_t value) {
    if (frame_count < ANALYZE_FRAMES) {
        /* Log amplitude registers (0x00-0x05) */
        if (reg >= 0x00 && reg <= 0x05) {
            uint8_t left = value & 0x0F;
            uint8_t right = (value >> 4) & 0x0F;
            fprintf(debug_log, "Frame %u, Ch%u: L=%u R=%u (0x%02X)\n",
                    frame_count, reg, left, right, value);
        }
        /* Log tone enable (0x14) */
        else if (reg == 0x14) {
            fprintf(debug_log, "Frame %u, ToneEn: 0x%02X ", frame_count, value);
            for (int i = 0; i < 6; i++) {
                fprintf(debug_log, "%c", (value & (1 << i)) ? '1' : '0');
            }
            fprintf(debug_log, "\n");
        }
        /* Log noise enable (0x15) */
        else if (reg == 0x15) {
            fprintf(debug_log, "Frame %u, NoiseEn: 0x%02X ", frame_count, value);
            for (int i = 0; i < 6; i++) {
                fprintf(debug_log, "%c", (value & (1 << i)) ? '1' : '0');
            }
            fprintf(debug_log, "\n");
        }
    }
}

int main(int argc, char *argv[]) {
    printf("Electron.cop Debug Analyzer\n");
    printf("===========================\n\n");

    if (argc < 2) {
        printf("Usage: %s <electron.cop>\n", argv[0]);
        return 1;
    }

    debug_log = fopen("electron_debug.log", "w");
    if (!debug_log) {
        printf("Error: Cannot create debug log\n");
        return 1;
    }

    fprintf(debug_log, "Analyzing first %u frames (%.1f seconds)\n\n",
            ANALYZE_FRAMES, (float)ANALYZE_FRAMES / 50.0);

    /* Load file */
    if (!etc_load(argv[1])) {
        printf("Error: Failed to load %s\n", argv[1]);
        fclose(debug_log);
        return 1;
    }

    printf("File loaded: %s\n", argv[1]);
    printf("Analyzing first %.1f seconds...\n", (float)ANALYZE_FRAMES / 50.0);

    /* Rewind to start */
    etc_rewind(0);

    /* Run frames */
    frame_count = 0;
    while (frame_count < ANALYZE_FRAMES && etc_update()) {
        frame_count++;

        if (frame_count % 50 == 0) {
            printf("  Analyzed %.1f seconds\n", (float)frame_count / 50.0);
        }
    }

    fclose(debug_log);

    printf("\nDebug log written to: electron_debug.log\n");
    printf("Total frames analyzed: %u\n", frame_count);

    return 0;
}

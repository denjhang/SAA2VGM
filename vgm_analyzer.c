/* VGM File Analyzer - Analyze SAA1099 register writes in VGM file */
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>

#define VGM_HEADER_SIZE 0x100
#define VGM_CMD_SAA1099 0xBD

typedef struct {
    uint8_t channels[6];  /* Amplitude for each channel */
    uint8_t frequency[6]; /* Frequency for each channel (reg 0x08-0x0D) */
    uint8_t octave[3];    /* Octave registers (reg 0x10-0x12) */
    uint8_t tone_enable;
    uint8_t noise_enable;
    bool active;  /* At least one channel has non-zero amplitude AND tone/noise enabled */
} FrameState;

int main(int argc, char *argv[]) {
    printf("VGM Analyzer for SAA1099\n");
    printf("========================\n\n");

    if (argc < 2) {
        printf("Usage: %s <file.vgm> [frames_to_analyze]\n", argv[0]);
        return 1;
    }

    int frames_to_analyze = 500;  /* Default: 10 seconds at 50Hz */
    if (argc >= 3) {
        frames_to_analyze = atoi(argv[2]);
    }

    FILE *f = fopen(argv[1], "rb");
    if (!f) {
        printf("Error: Cannot open %s\n", argv[1]);
        return 1;
    }

    /* Skip header */
    fseek(f, VGM_HEADER_SIZE, SEEK_SET);

    printf("Analyzing file: %s\n", argv[1]);
    printf("Frames to analyze: %d (%.1f seconds)\n\n",
           frames_to_analyze, (float)frames_to_analyze / 50.0);

    FrameState current_state = {0};
    int frame_count = 0;
    int sample_delay = 0;
    bool first_sound_found = false;
    int first_sound_frame = 0;
    int reg_write_count = 0;
    int wait_cmd_count = 0;

    while (!feof(f) && frame_count < frames_to_analyze) {
        uint8_t cmd = fgetc(f);

        if (feof(f)) break;

        if (cmd == 0x62 || cmd == 0x63) {
            /* Wait 1 frame (0x62 = 1/60s @ 735 samples, 0x63 = 1/50s @ 882 samples) */
            wait_cmd_count++;
            frame_count++;

            if (frame_count <= 10) {
                printf("Wait 0x%02X at frame %d\n", cmd, frame_count);
            }

            /* Check if any channel is active (has amplitude AND tone/noise enabled) */
            current_state.active = false;
            for (int i = 0; i < 6; i++) {
                uint8_t left = current_state.channels[i] & 0x0F;
                uint8_t right = (current_state.channels[i] >> 4) & 0x0F;
                bool has_amplitude = (left > 0 || right > 0);
                bool tone_enabled = (current_state.tone_enable & (1 << i)) != 0;
                bool noise_enabled = (current_state.noise_enable & (1 << i)) != 0;
                if (has_amplitude && (tone_enabled || noise_enabled)) {
                    current_state.active = true;
                    break;
                }
            }

            if (current_state.active && !first_sound_found) {
                first_sound_found = true;
                first_sound_frame = frame_count;
                printf("\n*** First sound detected at frame %d (%.2f seconds) ***\n\n",
                       frame_count, (float)frame_count / 50.0);
            }

            /* Print detailed state every second */
            if (frame_count % 50 == 0) {
                printf("Frame %d (%.1f sec):\n", frame_count, (float)frame_count / 50.0);
                printf("  Active: %s\n", current_state.active ? "YES" : "NO");

                for (int i = 0; i < 6; i++) {
                    uint8_t left = current_state.channels[i] & 0x0F;
                    uint8_t right = (current_state.channels[i] >> 4) & 0x0F;
                    bool tone_en = (current_state.tone_enable & (1 << i)) != 0;
                    bool noise_en = (current_state.noise_enable & (1 << i)) != 0;

                    printf("  Ch%d: L=%2u R=%2u %c%c",
                           i, left, right,
                           tone_en ? 'T' : '-',
                           noise_en ? 'N' : '-');

                    if (i % 2 == 1) printf("\n");
                    else printf("  ");
                }

                printf("  ToneEn: 0b");
                for (int i = 5; i >= 0; i--) {
                    printf("%c", (current_state.tone_enable & (1 << i)) ? '1' : '0');
                }
                printf("  NoiseEn: 0b");
                for (int i = 5; i >= 0; i--) {
                    printf("%c", (current_state.noise_enable & (1 << i)) ? '1' : '0');
                }
                printf("\n\n");
            }
        }
        else if (cmd == VGM_CMD_SAA1099) {
            /* SAA1099 register write */
            uint8_t reg = fgetc(f);
            uint8_t val = fgetc(f);
            reg_write_count++;

            if (frame_count <= 10 && reg >= 0x00 && reg <= 0x05) {
                printf("  Reg 0x%02X (Ch%u) = 0x%02X (L=%u R=%u)\n",
                       reg, reg, val, val & 0x0F, (val >> 4) & 0x0F);
            }

            /* Track registers */
            if (reg >= 0x00 && reg <= 0x05) {
                /* Amplitude */
                current_state.channels[reg] = val;
            }
            else if (reg >= 0x08 && reg <= 0x0D) {
                /* Frequency */
                current_state.frequency[reg - 0x08] = val;
            }
            else if (reg >= 0x10 && reg <= 0x12) {
                /* Octave */
                current_state.octave[reg - 0x10] = val;
            }
            else if (reg == 0x14) {
                current_state.tone_enable = val;
            }
            else if (reg == 0x15) {
                current_state.noise_enable = val;
            }
        }
        else if (cmd == 0x66) {
            /* End of sound data */
            break;
        }
        else {
            /* Unknown command - skip for now */
        }
    }

    fclose(f);

    printf("\n=== Analysis Summary ===\n");
    printf("Total frames analyzed: %d (%.1f seconds)\n",
           frame_count, (float)frame_count / 50.0);
    printf("Wait commands: %d\n", wait_cmd_count);
    printf("Register writes: %d\n", reg_write_count);
    if (first_sound_found) {
        printf("First sound at: frame %d (%.2f seconds)\n",
               first_sound_frame, (float)first_sound_frame / 50.0);
    } else {
        printf("WARNING: No sound detected in analyzed range!\n");
    }

    return 0;
}

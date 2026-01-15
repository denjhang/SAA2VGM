/*
 * etc2vgm - ETC/COP/SAA to VGM Converter
 * Created 2026-01-15
 *
 * Reuses RoboPlay's ETC player code for accurate conversion
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

/* VGM Format Constants */
#define VGM_HEADER_SIZE    256
#define VGM_CMD_SAA1099    0xBD
#define VGM_CMD_WAIT_882   0x63  /* 50Hz (882 samples @ 44.1kHz) */
#define VGM_CMD_DATA_END   0x66
#define VGM_SAMPLE_RATE    44100
#define VGM_REPLAY_FREQ    50

/* VGM Header Structure (200h bytes) */
typedef struct {
    char     ident[4];          /* 0x00: "Vgm " */
    uint32_t eof_offset;        /* 0x04: EOF offset */
    uint32_t version;           /* 0x08: Version */
    uint32_t sn76489_clock;     /* 0x0C */
    uint32_t ym2413_clock;      /* 0x10 */
    uint32_t gd3_offset;        /* 0x14: GD3 offset */
    uint32_t total_samples;     /* 0x18: Total samples */
    uint32_t loop_offset;       /* 0x1C: Loop offset */
    uint32_t loop_samples;      /* 0x20: Loop samples */
    uint32_t rate;              /* 0x24: Rate */
    uint16_t sn_feedback;       /* 0x28 */
    uint8_t  sn_shift_width;    /* 0x2A */
    uint8_t  sn_flags;          /* 0x2B */
    uint32_t ym2612_clock;      /* 0x2C */
    uint32_t ym2151_clock;      /* 0x30 */
    uint32_t vgm_data_offset;   /* 0x34: VGM data offset */
    uint32_t sega_pcm_clock;    /* 0x38 */
    uint32_t spcm_interface;    /* 0x3C */
    uint32_t rf5c68_clock;      /* 0x40 */
    uint32_t ym2203_clock;      /* 0x44 */
    uint32_t ym2608_clock;      /* 0x48 */
    uint32_t ym2610_clock;      /* 0x4C */
    uint32_t ym3812_clock;      /* 0x50 */
    uint32_t ym3526_clock;      /* 0x54 */
    uint32_t y8950_clock;       /* 0x58 */
    uint32_t ymf262_clock;      /* 0x5C */
    uint32_t ymf278b_clock;     /* 0x60 */
    uint32_t ymf271_clock;      /* 0x64 */
    uint32_t ymz280b_clock;     /* 0x68 */
    uint32_t rf5c164_clock;     /* 0x6C */
    uint32_t pwm_clock;         /* 0x70 */
    uint32_t ay8910_clock;      /* 0x74 */
    uint8_t  ay8910_chip_type;  /* 0x78 */
    uint8_t  ay8910_flags;      /* 0x79 */
    uint8_t  ym2203_ay_flags;   /* 0x7A */
    uint8_t  ym2608_ay_flags;   /* 0x7B */
    uint8_t  volume_modifier;   /* 0x7C */
    uint8_t  reserved1;         /* 0x7D */
    uint8_t  loop_base;         /* 0x7E */
    uint8_t  loop_modifier;     /* 0x7F */
    uint32_t gb_dmg_clock;      /* 0x80 */
    uint32_t nes_apu_clock;     /* 0x84 */
    uint32_t multipcm_clock;    /* 0x88 */
    uint32_t upd7759_clock;     /* 0x8C */
    uint32_t okim6258_clock;    /* 0x90 */
    uint8_t  okim6258_flags;    /* 0x94 */
    uint8_t  k054539_flags;     /* 0x95 */
    uint8_t  c140_chip_type;    /* 0x96 */
    uint8_t  reserved2;         /* 0x97 */
    uint32_t okim6295_clock;    /* 0x98 */
    uint32_t k051649_clock;     /* 0x9C */
    uint32_t k054539_clock;     /* 0xA0 */
    uint32_t huc6280_clock;     /* 0xA4 */
    uint32_t c140_clock;        /* 0xA8 */
    uint32_t k053260_clock;     /* 0xAC */
    uint32_t pokey_clock;       /* 0xB0 */
    uint32_t qsound_clock;      /* 0xB4 */
    uint32_t scsp_clock;        /* 0xB8 */
    uint32_t extra_offset;      /* 0xBC */
    uint32_t wonderswan_clock;  /* 0xC0 */
    uint32_t vsu_clock;         /* 0xC4 */
    uint32_t saa1099_clock;     /* 0xC8: SAA1099 clock */
    uint32_t es5503_clock;      /* 0xCC */
    uint32_t es5506_clock;      /* 0xD0 */
    uint8_t  es5503_channels;   /* 0xD4 */
    uint8_t  es5506_channels;   /* 0xD5 */
    uint8_t  c352_clock_divider;/* 0xD6 */
    uint8_t  reserved3;         /* 0xD7 */
    uint32_t x1_010_clock;      /* 0xD8 */
    uint32_t c352_clock;        /* 0xDC */
    uint32_t ga20_clock;        /* 0xE0 */
    uint8_t  reserved4[28];     /* 0xE4-0xFF */
} VGM_HEADER;

/* VGM Output Buffer */
static uint8_t *g_vgm_data = NULL;
static size_t g_vgm_capacity = 0;
static size_t g_vgm_size = 0;

/* Statistics */
static uint32_t g_total_frames = 0;
static uint32_t g_loop_frame = 0;
static bool g_loop_detected = false;
static uint32_t g_register_writes = 0;
static uint8_t g_prev_registers[32];

/* Track song position to detect real loop */
extern int g_etc_loop_count;  /* Exported from etc_patched.c */

/* External ETC player interface */
extern bool load(char *const file_name);
extern bool update(void);
extern float get_refresh(void);
extern void player_rewind(int8_t subsong);  /* Wrapper to avoid stdio.h conflict */

/* VGM Writing Functions */
void vgm_write_byte(uint8_t byte) {
    if (g_vgm_size >= g_vgm_capacity) {
        g_vgm_capacity = (g_vgm_capacity == 0) ? 65536 : g_vgm_capacity * 2;
        g_vgm_data = (uint8_t *)realloc(g_vgm_data, g_vgm_capacity);
        if (!g_vgm_data) {
            fprintf(stderr, "Error: Out of memory\n");
            exit(1);
        }
    }
    g_vgm_data[g_vgm_size++] = byte;
}

void vgm_write_saa1099(uint8_t reg, uint8_t val) {
    /* Only write if register value changed */
    /* Always write control register 0x1C and envelope generators 0x18, 0x19 */
    if (g_prev_registers[reg] != val || reg == 0x1C || reg == 0x18 || reg == 0x19) {
        vgm_write_byte(VGM_CMD_SAA1099);
        vgm_write_byte(reg);
        vgm_write_byte(val);
        g_register_writes++;
        g_prev_registers[reg] = val;
    }
}

/* Get current register snapshot for loop detection */
void get_register_snapshot(uint8_t *snapshot) {
    memcpy(snapshot, g_prev_registers, 26);
}

void vgm_write_wait(void) {
    vgm_write_byte(VGM_CMD_WAIT_882);
}

/* Write VGM File */
bool write_vgm(const char *filename) {
    FILE *f = fopen(filename, "wb");
    if (!f) {
        fprintf(stderr, "Error: Cannot create output file '%s'\n", filename);
        return false;
    }

    VGM_HEADER header;
    memset(&header, 0, sizeof(VGM_HEADER));

    /* VGM Header */
    memcpy(header.ident, "Vgm ", 4);
    header.version = 0x00000171;  /* Version 1.71 */
    header.saa1099_clock = 8000000;  /* 8 MHz */
    header.vgm_data_offset = sizeof(VGM_HEADER) - 0x34;
    header.total_samples = g_total_frames * (VGM_SAMPLE_RATE / VGM_REPLAY_FREQ);

    if (g_loop_detected && g_loop_frame > 0) {
        header.loop_offset = sizeof(VGM_HEADER) - 0x1C;
        header.loop_samples = (g_total_frames - g_loop_frame) * (VGM_SAMPLE_RATE / VGM_REPLAY_FREQ);
    }

    /* Write end marker */
    vgm_write_byte(VGM_CMD_DATA_END);

    /* Calculate EOF offset */
    header.eof_offset = sizeof(VGM_HEADER) + g_vgm_size - 4;

    /* Write header */
    fwrite(&header, 1, sizeof(VGM_HEADER), f);

    /* Write VGM data */
    fwrite(g_vgm_data, 1, g_vgm_size, f);

    fclose(f);

    printf("\nVGM file written: %s\n", filename);
    printf("  File size: %zu bytes\n", sizeof(VGM_HEADER) + g_vgm_size);
    printf("  Duration: %.2f seconds (%u frames)\n",
           (float)g_total_frames / VGM_REPLAY_FREQ, g_total_frames);
    printf("  Register writes: %u\n", g_register_writes);
    if (g_loop_detected) {
        printf("  Loop point: %.2f seconds (frame %u)\n",
               (float)g_loop_frame / VGM_REPLAY_FREQ, g_loop_frame);
    }

    return true;
}

/* Main */
int main(int argc, char *argv[]) {
    printf("etc2vgm - ETC/COP/SAA to VGM Converter\n");
    printf("Based on RoboPlay ETC player\n");
    printf("======================================\n\n");

    if (argc < 2) {
        printf("Usage: %s <input.etc/.cop/.saa> [output.vgm] [loops]\n", argv[0]);
        printf("  loops: Number of times to play the loop (default: 2)\n");
        return 1;
    }

    char *input_file = argv[1];
    char output_file[512];
    int loop_count = 2;  /* Default: play loop 2 times */

    if (argc >= 3) {
        strncpy(output_file, argv[2], sizeof(output_file) - 1);
        output_file[sizeof(output_file) - 1] = '\0';
    } else {
        /* Generate output filename */
        strncpy(output_file, input_file, sizeof(output_file) - 5);
        output_file[sizeof(output_file) - 5] = '\0';

        char *dot = strrchr(output_file, '.');
        if (dot && (dot > strrchr(output_file, '/') || dot > strrchr(output_file, '\\'))) {
            strcpy(dot, ".vgm");
        } else {
            strcat(output_file, ".vgm");
        }
    }

    if (argc >= 4) {
        loop_count = atoi(argv[3]);
        if (loop_count < 1) loop_count = 1;
        if (loop_count > 10) loop_count = 10;  /* Max 10 loops */
    }

    /* Load ETC file using original player code */
    printf("Loading: %s\n", input_file);
    if (!load(input_file)) {
        fprintf(stderr, "Error: Failed to load file\n");
        return 1;
    }

    /* Initialize playback */
    player_rewind(0);
    float refresh = get_refresh();
    printf("Refresh rate: %.2f Hz\n", refresh);
    printf("Loop count: %d\n", loop_count);

    /* Initialize previous register state */
    memset(g_prev_registers, 0, sizeof(g_prev_registers));

    /* Initialize SAA1099 */
    printf("\nConverting to VGM...\n");
    vgm_write_saa1099(0x1C, 0x02);  /* Disable all outputs */
    for (uint8_t i = 0; i < 0x20; i++)
        vgm_write_saa1099(i, 0x00);
    vgm_write_saa1099(0x1C, 0x01);  /* Enable outputs */

    /* Simulate playback */
    int frame_counter = 0;
    int silence_frames = 0;
    int max_silence = 200;  /* Stop after 4 seconds of silence */
    int max_frames = 50 * 60 * 60;  /* Max 60 minutes - enough for 10 loops of long songs */
    uint32_t prev_writes_count = 0;

    /* Track register state to detect actual loop */
    uint8_t reg_history[100][26];  /* Last 100 frames of register states */
    int history_pos = 0;
    bool loop_found = false;

    while (frame_counter < max_frames) {
        prev_writes_count = g_register_writes;
        int prev_loop_count = g_etc_loop_count;

        update();

        /* Check if loop count increased (hit loop marker at song end) */
        if (g_etc_loop_count > prev_loop_count && !g_loop_detected) {
            g_loop_frame = frame_counter;
            g_loop_detected = true;
            printf("\n  Loop detected at frame %d (%.1fs)\n",
                   frame_counter, (float)frame_counter / refresh);
        }

        /* After detecting loop, play the specified number of loops then stop */
        if (g_loop_detected) {
            uint32_t stop_frame = g_loop_frame * (loop_count + 1);  /* Initial + loop_count repeats */
            if (frame_counter >= stop_frame) {
                printf("\n  Stopping after playing loop %d times (total %.1fs)\n",
                       loop_count, (float)frame_counter / refresh);
                break;
            }
        }
        vgm_write_wait();
        g_total_frames++;
        frame_counter++;

        /* Check for silence (no register changes) */
        if (g_register_writes == prev_writes_count) {
            silence_frames++;
            if (silence_frames >= max_silence) {
                printf("\n  Stopping after %d frames of silence (%.1f seconds)\n",
                       silence_frames, (float)silence_frames / refresh);
                break;
            }
        } else {
            silence_frames = 0;
        }

        /* Progress indicator */
        if (frame_counter % 50 == 0) {
            printf("\r  Progress: %.1f seconds (%u reg writes)",
                   (float)frame_counter / refresh, g_register_writes);
            fflush(stdout);
        }

    }
    printf("\n");

    /* Write VGM file */
    if (!write_vgm(output_file)) {
        free(g_vgm_data);
        return 1;
    }

    free(g_vgm_data);
    return 0;
}

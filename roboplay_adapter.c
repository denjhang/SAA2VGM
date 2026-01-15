/*
 * roboplay_adapter.c
 * Adapter layer to capture SAA1099 register writes from RoboPlay's ETC player
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

/* Player interface definitions - simplified for converter use */
#define INTERFACE_MAJOR_VERSION 2
#define INTERFACE_MINOR_VERSION 0

#define ROBO_PLAYER_BASE 0x4000
#define DATA_SEGMENT_BASE 0x8000
#define DATA_SEGMENT_SIZE 0x4000

typedef enum {
    ROBOPLAY_SEEK_START,
    ROBOPLAY_SEEK_CURRENT,
    ROBOPLAY_SEEK_END
} roboplay_seek;

typedef enum {
    ROBOPLAY_OPL_MODE_OPL2,
    ROBOPLAY_OPL_MODE_OPL3,
    ROBOPLAY_OPL_MODE_OPL4
} roboplay_opl_mode;

typedef struct {
    char signature[8];
    uint8_t major_version;
    uint8_t minor_version;

    /* Player functions */
    bool(*load)(const char *file_name);
    bool(*update)(void);
    void(*rewind)(const uint8_t subsong);
    void(*command)(const uint8_t id);
    float(*get_refresh)(void);
    uint8_t(*get_subsongs)(void);
    char*(*get_player_info)(void);
    char*(*get_title)(void);
    char*(*get_author)(void);
    char*(*get_description)(void);

    /* Callbacks */
    void(*open)(const char *file_name, const bool local);
    uint16_t(*read)(const void *destination, const uint16_t length);
    void(*close)(void);
    bool(*exists)(char *const file_name);
    void(*seek)(int32_t offset, roboplay_seek whence);
    uint8_t(*get_new_segment)(void);
    void(*set_segment)(const uint8_t segment);
    void(*set_default_segment)(void);
    void(*update_refresh)(void);

    /* Sound chip callbacks */
    void(*opl4_set_mode)(const roboplay_opl_mode mode);
    void(*opl4_write_fm_1)(const uint8_t reg, const uint8_t value);
    void(*opl4_write_fm_2)(const uint8_t reg, const uint8_t value);
    void(*opl4_write_wave)(const uint8_t reg, const uint8_t value);
    void(*opl4_write_wave_data)(const uint8_t *const data, const uint16_t size);
    uint8_t(*opl4_read_status)(void);
    uint8_t(*opl4_read_fm_1)(const uint8_t reg);
    uint8_t(*opl4_read_fm_2)(const uint8_t reg);
    uint8_t(*opl4_read_wave_register)(const uint8_t reg);
    void(*opl4_wait_for_load)(void);

    void(*psg_write)(const uint8_t reg, const uint8_t value);
    uint8_t(*psg_read)(const uint8_t reg);
    void(*psg2_write)(const uint8_t reg, const uint8_t value);
    uint8_t(*psg2_read)(const uint8_t reg);

    void(*scc_set_waveform)(uint8_t channel, uint8_t *waveform);
    void(*scc_set_frequency)(uint8_t channel, uint16_t frequency);
    void(*scc_set_volume)(uint8_t channel, uint8_t volume);
    void(*scc_write_register)(uint8_t reg, uint8_t value);

    void(*opm_write)(const uint8_t reg, const uint8_t value);
    uint8_t(*opm_read_status)(void);

    void(*midi_send_data_1)(const uint8_t data_1);
    void(*midi_send_data_2)(const uint8_t data_1, const uint8_t data_2);
    void(*midi_send_data_3)(const uint8_t data_1, const uint8_t data_2, const uint8_t data_3);

    /* SAA1099 callback - this is what we intercept */
    void(*soundstar_write)(const uint8_t reg, const uint8_t value);

    void(*msx_audio_write)(const uint8_t reg, const uint8_t value);
    uint8_t(*msx_audio_read_status)(void);
    void(*msx_audio_write_adpcm_data)(const uint8_t *const data, const uint16_t size);

    void(*msx_music_write)(const uint8_t reg, const uint8_t value);
} ROBO_PLAYER_INTERFACE;

/* Global file handle and buffer */
static FILE *g_file = NULL;
static size_t g_file_pos = 0;
static size_t g_file_size = 0;

/* Allocate data segment at expected address for ETC player */
uint8_t g_data_segment[DATA_SEGMENT_SIZE] __attribute__((aligned(16)));
static uint8_t *g_data_segment_ptr = NULL;

/* External VGM writing function */
extern void vgm_write_saa1099(uint8_t reg, uint8_t val);

/* File I/O callbacks */
static void adapter_open(const char *file_name, const bool local) {
    g_file = fopen(file_name, "rb");
    if (!g_file) {
        fprintf(stderr, "Error: Cannot open file '%s'\n", file_name);
        return;
    }

    fseek(g_file, 0, SEEK_END);
    g_file_size = ftell(g_file);
    fseek(g_file, 0, SEEK_SET);
    g_file_pos = 0;

    /* Initialize data segment pointer */
    if (g_data_segment_ptr == NULL) {
        g_data_segment_ptr = g_data_segment;
    }
}

static uint16_t adapter_read(const void *destination, const uint16_t length) {
    if (!g_file) return 0;

    /* Check if destination is the expected DATA_SEGMENT_BASE */
    if ((uintptr_t)destination == DATA_SEGMENT_BASE) {
        /* Read into our allocated data segment */
        size_t bytes_read = fread(g_data_segment, 1, length < DATA_SEGMENT_SIZE ? length : DATA_SEGMENT_SIZE, g_file);
        g_file_pos += bytes_read;
        return (uint16_t)bytes_read;
    } else {
        /* Read into provided destination */
        size_t bytes_read = fread((void *)destination, 1, length, g_file);
        g_file_pos += bytes_read;
        return (uint16_t)bytes_read;
    }
}

static void adapter_close(void) {
    if (g_file) {
        fclose(g_file);
        g_file = NULL;
    }
}

static bool adapter_exists(char *const file_name) {
    FILE *f = fopen(file_name, "rb");
    if (f) {
        fclose(f);
        return true;
    }
    return false;
}

static void adapter_seek(int32_t offset, roboplay_seek whence) {
    if (!g_file) return;

    int origin = SEEK_SET;
    if (whence == ROBOPLAY_SEEK_CURRENT) origin = SEEK_CUR;
    else if (whence == ROBOPLAY_SEEK_END) origin = SEEK_END;

    fseek(g_file, offset, origin);
    g_file_pos = ftell(g_file);
}

/* SAA1099 register write callback - intercept and send to VGM */
static void adapter_soundstar_write(const uint8_t reg, const uint8_t value) {
    vgm_write_saa1099(reg, value);
}

/* Dummy callbacks (not used in converter) */
static uint8_t adapter_get_new_segment(void) { return 0; }
static void adapter_set_segment(const uint8_t segment) {}
static void adapter_set_default_segment(void) {}
static void adapter_update_refresh(void) {}
static void adapter_opl4_set_mode(const roboplay_opl_mode mode) {}
static void adapter_opl4_write_fm_1(const uint8_t reg, const uint8_t value) {}
static void adapter_opl4_write_fm_2(const uint8_t reg, const uint8_t value) {}
static void adapter_opl4_write_wave(const uint8_t reg, const uint8_t value) {}
static void adapter_opl4_write_wave_data(const uint8_t *const data, const uint16_t size) {}
static uint8_t adapter_opl4_read_status(void) { return 0; }
static uint8_t adapter_opl4_read_fm_1(const uint8_t reg) { return 0; }
static uint8_t adapter_opl4_read_fm_2(const uint8_t reg) { return 0; }
static uint8_t adapter_opl4_read_wave_register(const uint8_t reg) { return 0; }
static void adapter_opl4_wait_for_load(void) {}
static void adapter_psg_write(const uint8_t reg, const uint8_t value) {}
static uint8_t adapter_psg_read(const uint8_t reg) { return 0; }
static void adapter_psg2_write(const uint8_t reg, const uint8_t value) {}
static uint8_t adapter_psg2_read(const uint8_t reg) { return 0; }
static void adapter_scc_set_waveform(uint8_t channel, uint8_t *waveform) {}
static void adapter_scc_set_frequency(uint8_t channel, uint16_t frequency) {}
static void adapter_scc_set_volume(uint8_t channel, uint8_t volume) {}
static void adapter_scc_write_register(uint8_t reg, uint8_t value) {}
static void adapter_opm_write(const uint8_t reg, const uint8_t value) {}
static uint8_t adapter_opm_read_status(void) { return 0; }
static void adapter_midi_send_data_1(const uint8_t data_1) {}
static void adapter_midi_send_data_2(const uint8_t data_1, const uint8_t data_2) {}
static void adapter_midi_send_data_3(const uint8_t data_1, const uint8_t data_2, const uint8_t data_3) {}
static void adapter_msx_audio_write(const uint8_t reg, const uint8_t value) {}
static uint8_t adapter_msx_audio_read_status(void) { return 0; }
static void adapter_msx_audio_write_adpcm_data(const uint8_t *const data, const uint16_t size) {}
static void adapter_msx_music_write(const uint8_t reg, const uint8_t value) {}

/* Initialize the adapter interface */
static ROBO_PLAYER_INTERFACE g_interface = {
    .signature = "ROBOPLYR",
    .major_version = INTERFACE_MAJOR_VERSION,
    .minor_version = INTERFACE_MINOR_VERSION,

    /* File I/O */
    .open = adapter_open,
    .read = adapter_read,
    .close = adapter_close,
    .exists = adapter_exists,
    .seek = adapter_seek,

    /* Segments */
    .get_new_segment = adapter_get_new_segment,
    .set_segment = adapter_set_segment,
    .set_default_segment = adapter_set_default_segment,
    .update_refresh = adapter_update_refresh,

    /* OPL4 */
    .opl4_set_mode = adapter_opl4_set_mode,
    .opl4_write_fm_1 = adapter_opl4_write_fm_1,
    .opl4_write_fm_2 = adapter_opl4_write_fm_2,
    .opl4_write_wave = adapter_opl4_write_wave,
    .opl4_write_wave_data = adapter_opl4_write_wave_data,
    .opl4_read_status = adapter_opl4_read_status,
    .opl4_read_fm_1 = adapter_opl4_read_fm_1,
    .opl4_read_fm_2 = adapter_opl4_read_fm_2,
    .opl4_read_wave_register = adapter_opl4_read_wave_register,
    .opl4_wait_for_load = adapter_opl4_wait_for_load,

    /* PSG */
    .psg_write = adapter_psg_write,
    .psg_read = adapter_psg_read,
    .psg2_write = adapter_psg2_write,
    .psg2_read = adapter_psg2_read,

    /* SCC */
    .scc_set_waveform = adapter_scc_set_waveform,
    .scc_set_frequency = adapter_scc_set_frequency,
    .scc_set_volume = adapter_scc_set_volume,
    .scc_write_register = adapter_scc_write_register,

    /* OPM */
    .opm_write = adapter_opm_write,
    .opm_read_status = adapter_opm_read_status,

    /* MIDI */
    .midi_send_data_1 = adapter_midi_send_data_1,
    .midi_send_data_2 = adapter_midi_send_data_2,
    .midi_send_data_3 = adapter_midi_send_data_3,

    /* SAA1099 - THIS IS THE KEY INTERCEPTION POINT */
    .soundstar_write = adapter_soundstar_write,

    /* MSX-AUDIO/MUSIC */
    .msx_audio_write = adapter_msx_audio_write,
    .msx_audio_read_status = adapter_msx_audio_read_status,
    .msx_audio_write_adpcm_data = adapter_msx_audio_write_adpcm_data,
    .msx_music_write = adapter_msx_music_write,
};

/* Export the interface pointer for the player to use */
ROBO_PLAYER_INTERFACE *g_roboplay_interface = &g_interface;


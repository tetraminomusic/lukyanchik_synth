#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <assert.h>
#include "parameters.h"
#include "presets.h"

typedef struct { unsigned char data[1024]; size_t size; size_t pos; size_t chunk; } MemStream;

static int64_t mem_write(const clap_ostream_t *stream, const void *buffer, uint64_t size) {
    MemStream *m = (MemStream *)stream->ctx;
    uint64_t n = size < m->chunk ? size : m->chunk;
    memcpy(m->data + m->size, buffer, (size_t)n);
    m->size += (size_t)n;
    return (int64_t)n;
}

static int64_t mem_read(const clap_istream_t *stream, void *buffer, uint64_t size) {
    MemStream *m = (MemStream *)stream->ctx;
    uint64_t left = m->size - m->pos;
    uint64_t n = size < left ? size : left;
    if (n > m->chunk) n = m->chunk;
    memcpy(buffer, m->data + m->pos, (size_t)n);
    m->pos += (size_t)n;
    return (int64_t)n;
}

int main(void) {
    GranularSynth *synth = (GranularSynth *)calloc(1, sizeof(GranularSynth));
    assert(synth != NULL);

    params_init_defaults(synth);

    synth->values[PARAM_GRAIN_SIZE] = 142.5;
    synth->values[PARAM_DENSITY] = 73.2;
    synth->values[PARAM_CUTOFF] = 4321.0;
    synth->values[PARAM_RESONANCE] = 3.14;
    synth->values[PARAM_REVERB_MIX] = 0.88;

    const char *test_path = "test_temp_preset.lukyan";

    bool saved = presets_save_to_file(synth, test_path);
    assert(saved == true);

    params_init_defaults(synth);
    assert(synth->values[PARAM_GRAIN_SIZE] != 142.5);

    bool loaded = presets_load_from_file(synth, test_path);
    assert(loaded == true);

    assert(fabs(synth->values[PARAM_GRAIN_SIZE] - 142.5) < 1e-4);
    assert(fabs(synth->values[PARAM_DENSITY] - 73.2) < 1e-4);
    assert(fabs(synth->values[PARAM_CUTOFF] - 4321.0) < 1e-4);
    assert(fabs(synth->values[PARAM_RESONANCE] - 3.14) < 1e-4);
    assert(fabs(synth->values[PARAM_REVERB_MIX] - 0.88) < 1e-4);

    remove(test_path);

    strncpy(synth->gui.current_preset_name, "My_Preset.lukyan", sizeof(synth->gui.current_preset_name) - 1);
    synth->values[PARAM_GRAIN_SIZE] = 91.25;

    MemStream mem;
    memset(&mem, 0, sizeof(mem));
    mem.chunk = 37;
    clap_ostream_t out = { .ctx = &mem, .write = mem_write };
    assert(params_state_save(synth, &out) == true);

    params_init_defaults(synth);
    memset(synth->gui.current_preset_name, 0, sizeof(synth->gui.current_preset_name));

    mem.pos = 0;
    clap_istream_t in = { .ctx = &mem, .read = mem_read };
    assert(params_state_load(synth, &in) == true);
    assert(fabs(synth->values[PARAM_GRAIN_SIZE] - 91.25) < 1e-9);
    assert(strcmp(synth->gui.current_preset_name, "My_Preset.lukyan") == 0);

    memset(&mem, 0, sizeof(mem));
    mem.chunk = 1024;
    memcpy(mem.data, synth->values, sizeof(synth->values));
    mem.size = sizeof(synth->values);
    strncpy(synth->gui.current_preset_name, "Keep_Me", sizeof(synth->gui.current_preset_name) - 1);
    assert(params_state_load(synth, &in) == true);
    assert(strcmp(synth->gui.current_preset_name, "Keep_Me") == 0);

    free(synth);

    printf("[PASSED] Preset roundtrip test: File format serialization verified\n");
    return 0;
}
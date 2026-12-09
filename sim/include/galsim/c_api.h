/*
 * Stable C interface of the simulation core.
 *
 * This is the boundary that the presentation layer (Unreal Engine) and external
 * tools (Python reports) use. It exposes only plain C types so that it can be
 * consumed from any compiler or language without ABI problems. It grows with the
 * game; every breaking change bumps GALSIM_API_VERSION.
 */
#ifndef GALSIM_C_API_H
#define GALSIM_C_API_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GALSIM_API_VERSION 1u

typedef struct galsim_world galsim_world;

typedef struct galsim_date {
    int32_t year;        /* Astronomical year: 0 = 1 BCE, -136 = 137 BCE. */
    int32_t day_of_year; /* 0..364 */
} galsim_date;

/* One entry of the world's event log (kinds: galsim/event_kinds.hpp). */
typedef struct galsim_event {
    int64_t day;      /* Days elapsed since the start of the game. */
    int64_t value;    /* Kind-specific payload. */
    uint32_t kind;
    uint32_t subject; /* 0 = none */
    uint32_t object;  /* 0 = none */
    uint32_t reserved;
} galsim_event;

uint32_t galsim_api_version(void);

/* Returns NULL on allocation failure. */
galsim_world* galsim_world_create(uint64_t seed, int32_t start_year);
void galsim_world_destroy(galsim_world* world);

void galsim_world_step_days(galsim_world* world, int64_t days);
galsim_date galsim_world_date(const galsim_world* world);
int64_t galsim_world_days_elapsed(const galsim_world* world);
uint64_t galsim_world_state_hash(const galsim_world* world);

/*
 * Save game. Writes the save into `out` if `capacity` is large enough and
 * always returns the number of bytes the save needs (0 for a NULL world).
 * Typical use: call once with out = NULL to get the size, then again.
 */
size_t galsim_world_save(const galsim_world* world, uint8_t* out, size_t capacity);

/* Returns 1 on success; on failure returns 0 and leaves the world unchanged. */
int galsim_world_load(galsim_world* world, const uint8_t* data, size_t size);

/* Event log, oldest first. galsim_world_event returns 1 and fills `out` if
 * `index` is valid; otherwise returns 0 and leaves `out` untouched. */
uint64_t galsim_world_event_count(const galsim_world* world);
int galsim_world_event(const galsim_world* world, uint64_t index, galsim_event* out);

#ifdef __cplusplus
}
#endif

#endif /* GALSIM_C_API_H */

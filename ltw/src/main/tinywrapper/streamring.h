/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */

#ifndef LTW_STREAMRING_H
#define LTW_STREAMRING_H

#include <stdbool.h>
#include <stddef.h>
#include <GLES3/gl3.h>
#include "libraryinternal.h"

#define STREAM_RING_MAX_SLOTS 64
#define STREAM_RING_FAILED ((size_t) -1)

typedef struct {
    GLuint buffer;
    size_t capacity;
    size_t slot_bytes;
    size_t slot_count;
    size_t offset;
    GLsync fences[STREAM_RING_MAX_SLOTS];
    bool ready;
    bool attempted;
} stream_ring_t;

INTERNAL bool stream_ring_init(stream_ring_t *ring, GLenum target, size_t capacity);
INTERNAL size_t stream_ring_alloc(stream_ring_t *ring, size_t size);
INTERNAL void stream_ring_frame_fence(stream_ring_t *ring);
INTERNAL void ltw_stream_rings_frame(void);

#endif //LTW_STREAMRING_H

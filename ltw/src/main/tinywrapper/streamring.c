/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */

#include "streamring.h"
#include "egl.h"
#include "env.h"
#include "stats.h"
#include <stdlib.h>

static bool stream_ring_disabled;

__attribute__((constructor)) static void stream_ring_init_env() {
    stream_ring_disabled = env_istrue("LTW_NO_STREAM_RING");
}

bool stream_ring_init(stream_ring_t *ring, GLenum target, size_t capacity) {
    if(ring->attempted) return ring->ready;
    ring->attempted = true;
    ring->ready = false;
    if(stream_ring_disabled || capacity == 0) return false;
    ring->capacity = capacity;
    ring->slot_count = STREAM_RING_MAX_SLOTS;
    ring->slot_bytes = capacity / ring->slot_count;
    if(ring->slot_bytes == 0) {
        ring->slot_bytes = 1;
        ring->slot_count = capacity;
        if(ring->slot_count > STREAM_RING_MAX_SLOTS) return false;
    }
    ring->offset = 0;
    for(size_t i = 0; i < STREAM_RING_MAX_SLOTS; i++) ring->fences[i] = NULL;
    es3_functions.glGenBuffers(1, &ring->buffer);
    es3_functions.glBindBuffer(target, ring->buffer);
    es3_functions.glBufferData(target, (GLsizeiptr) capacity, NULL, GL_STREAM_DRAW);
    if(es3_functions.glGetError() != GL_NO_ERROR) {
        ring->buffer = 0;
        return false;
    }
    ring->ready = true;
    return true;
}

static void stream_ring_wait_range(stream_ring_t *ring, size_t start, size_t size) {
    size_t first_slot = start / ring->slot_bytes;
    size_t last_slot = (start + size - 1) / ring->slot_bytes;
    if(last_slot >= ring->slot_count) last_slot = ring->slot_count - 1;
    for(size_t slot = first_slot; slot <= last_slot && slot < STREAM_RING_MAX_SLOTS; slot++) {
        GLsync fence = ring->fences[slot];
        if(fence != NULL) {
            ltw_stats_count_ring_wait();
            es3_functions.glClientWaitSync(fence, GL_SYNC_FLUSH_COMMANDS_BIT, GL_TIMEOUT_IGNORED);
            es3_functions.glDeleteSync(fence);
            ring->fences[slot] = NULL;
        }
    }
}

size_t stream_ring_alloc(stream_ring_t *ring, size_t size) {
    if(!ring->ready || size == 0 || size > ring->capacity) return STREAM_RING_FAILED;
    size = (size + 15u) & ~((size_t) 15u);
    if(size > ring->capacity) return STREAM_RING_FAILED;
    if(ring->offset + size > ring->capacity) ring->offset = 0;
    stream_ring_wait_range(ring, ring->offset, size);
    size_t result = ring->offset;
    ring->offset = result + size;
    if(ring->offset >= ring->capacity) ring->offset = 0;
    return result;
}

void stream_ring_frame_fence(stream_ring_t *ring) {
    if(!ring->ready) return;
    size_t slot = ring->offset / ring->slot_bytes;
    if(slot >= ring->slot_count) slot = ring->slot_count - 1;
    GLsync old = ring->fences[slot];
    if(old != NULL) es3_functions.glDeleteSync(old);
    ring->fences[slot] = es3_functions.glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
}

void ltw_stream_rings_frame(void) {
    if(!current_context) return;
    stream_ring_frame_fence(&current_context->index_ring);
    stream_ring_frame_fence(&current_context->basevertex.ring);
}

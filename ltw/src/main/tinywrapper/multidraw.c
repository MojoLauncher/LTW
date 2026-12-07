/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */

#include <proc.h>
#include <egl.h>
#include <stats.h>
#include <stdlib.h>
#include "basevertex.h"
#include "streamring.h"

static size_t index_ring_capacity(void) {
    const char* value = getenv("LTW_STREAM_RING_MB");
    long mb = 4;
    if(value != NULL && *value != 0) {
        char* end = NULL;
        long parsed = strtol(value, &end, 10);
        if(end != value && parsed >= 1 && parsed <= 64) mb = parsed;
    }
    return (size_t) mb * 1024u * 1024u;
}
void glMultiDrawArrays( GLenum mode, GLint *first, GLsizei *count, GLsizei primcount )
{
    // We'd need to merge each buffer attached to the VBO to properly achieve this. Nuh-uh. Aint no way im doin allat
    if(!current_context) return;
    GLsizei issued = 0;
    for (int i = 0; i < primcount; i++) {
        if (count[i] > 0) {
            es3_functions.glDrawArrays(mode, first[i], count[i]);
            issued++;
        }
    }
    ltw_stats_count_draw(issued);
}

void glMultiDrawElements( GLenum mode, GLsizei *count, GLenum type, const void * const *indices, GLsizei primcount )
{
    if(!current_context) return;
    GLint elementbuffer;
    es3_functions.glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &elementbuffer);
    GLsizei total = 0, offset = 0, typebytes = type_bytes(type);
    for (GLsizei i = 0; i < primcount; i++) {
        total += count[i];
    }
    size_t bytes = (size_t) total * (size_t) typebytes;
    stream_ring_t *ring = &current_context->index_ring;
    if(!ring->attempted) stream_ring_init(ring, GL_COPY_WRITE_BUFFER, index_ring_capacity());
    size_t ring_offset = stream_ring_alloc(ring, bytes);
    bool ring_path = ring_offset != STREAM_RING_FAILED;
    if(!ring_path) ring_offset = 0;
    GLuint upload_buffer = ring_path ? ring->buffer : current_context->multidraw_element_buffer;
    es3_functions.glBindBuffer(GL_COPY_WRITE_BUFFER, upload_buffer);
    if(ring_path) {
        ltw_stats_count_ring_alloc();
    }else {
        ltw_stats_count_ring_fallback();
        es3_functions.glBufferData(GL_COPY_WRITE_BUFFER, (GLsizeiptr) bytes, NULL, GL_STREAM_DRAW);
    }
    for (GLsizei i = 0; i < primcount; i++) {
        GLsizei icount = count[i];
        if(icount == 0) continue;
        icount *= typebytes;
        if(elementbuffer != 0) {
            es3_functions.glCopyBufferSubData(GL_ELEMENT_ARRAY_BUFFER, GL_COPY_WRITE_BUFFER, (GLintptr)indices[i], (GLintptr)(ring_offset + (size_t)offset), icount);
        }else {
            es3_functions.glBufferSubData(GL_COPY_WRITE_BUFFER, (GLintptr)(ring_offset + (size_t)offset), icount, indices[i]);
        }
        offset += icount;
    }
    es3_functions.glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, upload_buffer);
    es3_functions.glDrawElements(mode, total, type, (const void*)(uintptr_t)ring_offset);
    if(elementbuffer != 0) es3_functions.glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, elementbuffer);
    ltw_stats_count_draw(1);

}

void glMultiDrawElementsIndirect(GLenum mode, GLenum type, const void *indirect, GLsizei drawcount, GLsizei stride){
    if(!current_context) return;
    if(current_context->multidraw_indirect) {
        es3_functions.glMultiDrawElementsIndirectEXT(mode, type, indirect, drawcount, stride);
        ltw_stats_count_draw(drawcount);
    }
    // TODO: handle MDI emulation if needed
}

void glMultiDrawArraysIndirect(GLenum mode, const void *indirect, GLsizei drawcount, GLsizei stride) {
    if(!current_context) return;
    if(current_context->multidraw_indirect) {
        es3_functions.glMultiDrawArraysIndirectEXT(mode, indirect, drawcount, stride);
        ltw_stats_count_draw(drawcount);
    }
}
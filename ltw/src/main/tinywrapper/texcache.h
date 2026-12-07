/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */

#ifndef LTW_TEXCACHE_H
#define LTW_TEXCACHE_H

#include <stdbool.h>
#include <stdint.h>
#include <GLES3/gl3.h>
#include "libraryinternal.h"

typedef struct {
    GLint internalformat;
    uint8_t known_format;
    uint8_t known_depth;
    uint8_t depth_type;
} tex_desc_t;

INTERNAL void texcache_track_binding(GLenum target, GLuint texture);
INTERNAL GLuint texcache_tracked_binding(GLenum target);
INTERNAL tex_desc_t* texcache_get(GLuint texture, GLint level, bool create);
INTERNAL void texcache_invalidate(GLuint texture);
INTERNAL void texcache_record(GLuint texture, GLint level, GLint internalformat);

#endif //LTW_TEXCACHE_H

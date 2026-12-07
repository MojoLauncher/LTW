/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */

#include "texcache.h"
#include "egl.h"
#include "env.h"
#include <stdlib.h>

#define TEXCACHE_MAX_LEVELS 16
#define TEXCACHE_MAX_TEXTURE_ID ((GLuint)1 << 25)

static bool texcache_enabled = true;

__attribute__((constructor)) static void texcache_init_env() {
    texcache_enabled = !env_istrue("LTW_NO_TEXSTATE_CACHE");
}

static void* texcache_key(GLuint texture, GLint level) {
    return (void*)(uintptr_t)(((uint64_t)texture << 6) | (uint64_t)(uint32_t)level);
}

void texcache_track_binding(GLenum target, GLuint texture) {
    if(!current_context || !current_context->texbind_map) return;
    GLenum query = get_textarget_query_param(target);
    if(!query) return;
    unordered_map_put(current_context->texbind_map, (void*)(uintptr_t)query, (void*)(uintptr_t)texture);
}

GLuint texcache_tracked_binding(GLenum target) {
    if(!current_context || !current_context->texbind_map) return 0;
    GLenum query = get_textarget_query_param(target);
    if(!query) return 0;
    return (GLuint)(uintptr_t)unordered_map_get(current_context->texbind_map, (void*)(uintptr_t)query);
}

tex_desc_t* texcache_get(GLuint texture, GLint level, bool create) {
    if(!texcache_enabled || !current_context || !current_context->texdesc_map) return NULL;
    if(level < 0 || level >= TEXCACHE_MAX_LEVELS) return NULL;
    if(texture == 0 || texture >= TEXCACHE_MAX_TEXTURE_ID) return NULL;
    void* key = texcache_key(texture, level);
    tex_desc_t* desc = unordered_map_get(current_context->texdesc_map, key);
    if(desc == NULL && create) {
        desc = calloc(1, sizeof(tex_desc_t));
        if(desc == NULL) return NULL;
        unordered_map_put(current_context->texdesc_map, key, desc);
    }
    return desc;
}

void texcache_invalidate(GLuint texture) {
    if(!current_context || !current_context->texdesc_map) return;
    if(texture == 0 || texture >= TEXCACHE_MAX_TEXTURE_ID) return;
    for(GLint level = 0; level < TEXCACHE_MAX_LEVELS; level++) {
        tex_desc_t* desc = unordered_map_remove(current_context->texdesc_map, texcache_key(texture, level));
        if(desc) free(desc);
    }
}

static bool texcache_is_depth_or_stencil(GLenum internalformat) {
    switch (internalformat) {
        case GL_DEPTH_COMPONENT16:
        case GL_DEPTH_COMPONENT24:
        case GL_DEPTH_COMPONENT32F:
        case GL_DEPTH24_STENCIL8:
        case GL_DEPTH32F_STENCIL8:
        case GL_STENCIL_INDEX8:
            return true;
        default:
            return false;
    }
}

void texcache_record(GLuint texture, GLint level, GLint internalformat) {
    tex_desc_t* desc = texcache_get(texture, level, true);
    if(desc == NULL) return;
    desc->internalformat = internalformat;
    desc->known_format = 1;
    desc->known_depth = 1;
    desc->depth_type = texcache_is_depth_or_stencil(internalformat);
}

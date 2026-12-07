/**
 * Created by: artDev, DuyKhanhTran
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */
#include <stdio.h>
#include <dlfcn.h>

#include <stdbool.h>
#include "GL/gl.h"
#include <GLES3/gl3.h>
#include "string_utils.h"
#include <stdlib.h>
#include <string.h>
#include "proc.h"
#include "egl.h"
#include "glformats.h"
#include "main.h"
#include "unpack.h"
#include "libraryinternal.h"
#include "env.h"
#include "texcache.h"
#include "stats.h"

#if defined(GIT_HASH) && defined(GIT_BRANCH)
#define GL_VERSION_STRING "%u.%u OpenLTW git-" GIT_HASH " [" GIT_BRANCH "] (" BUILD_DATE ")"
#else
#define GL_VERSION_STRING "%u.%u OpenLTW local build (" BUILD_DATE ")"
#endif

static unsigned int gl_major = 3;
static unsigned int gl_minor = 3;

static bool extract_gl_version(const char* version) {
    if(!version) return false;
    unsigned int major, minor;
    sscanf(version, "%u.%u", &major, &minor);
    if((major < 2 || major > 4) || minor > 9) {
        return false;
    }
    gl_major = major;
    gl_minor = minor;
    return true;
}

void glClearDepth(GLdouble depth) {
    if(!current_context) return;
    es3_functions.glClearDepthf((GLfloat) depth);
}

void *glMapBuffer(GLenum target, GLenum access) {
    if(!current_context) return NULL;

    GLenum access_range;
    GLint length;

    switch (target) {
        // GL 4.2
        case GL_ATOMIC_COUNTER_BUFFER:
        // GL 4.3
        case GL_DISPATCH_INDIRECT_BUFFER:
        case GL_SHADER_STORAGE_BUFFER:
        // GL 4.4
        case GL_QUERY_BUFFER:
            printf("ERROR: glMapBuffer unsupported target=0x%x\n", target);
            break; // not supported for now
	    case GL_DRAW_INDIRECT_BUFFER:
        case GL_TEXTURE_BUFFER:
            printf("ERROR: glMapBuffer unimplemented target=0x%x\n", target);
            break;
    }

    switch (access) {
        case GL_READ_ONLY:
            access_range = GL_MAP_READ_BIT;
            break;

        case GL_WRITE_ONLY:
            access_range = GL_MAP_WRITE_BIT;
            break;

        case GL_READ_WRITE:
            access_range = GL_MAP_READ_BIT | GL_MAP_WRITE_BIT;
            break;
    }

    es3_functions.glGetBufferParameteriv(target, GL_BUFFER_SIZE, &length);
    return es3_functions.glMapBufferRange(target, 0, length, access_range);
}

INTERNAL int isProxyTexture(GLenum target) {
    switch (target) {
        case GL_PROXY_TEXTURE_1D:
        case GL_PROXY_TEXTURE_2D:
        case GL_PROXY_TEXTURE_3D:
        case GL_PROXY_TEXTURE_RECTANGLE_ARB:
            return 1;
    }
    return 0;
}

INTERNAL GLenum get_textarget_query_param(GLenum target) {
    switch (target) {
        case GL_TEXTURE_2D:
            return GL_TEXTURE_BINDING_2D;
        case GL_TEXTURE_2D_MULTISAMPLE:
            return GL_TEXTURE_BINDING_2D_MULTISAMPLE;
        case GL_TEXTURE_2D_MULTISAMPLE_ARRAY:
            return GL_TEXTURE_BINDING_2D_MULTISAMPLE_ARRAY;
        case GL_TEXTURE_3D:
            return GL_TEXTURE_BINDING_3D;
        case GL_TEXTURE_2D_ARRAY:
            return GL_TEXTURE_BINDING_2D_ARRAY;
        case GL_TEXTURE_CUBE_MAP_NEGATIVE_X:
        case GL_TEXTURE_CUBE_MAP_NEGATIVE_Y:
        case GL_TEXTURE_CUBE_MAP_NEGATIVE_Z:
        case GL_TEXTURE_CUBE_MAP_POSITIVE_X:
        case GL_TEXTURE_CUBE_MAP_POSITIVE_Y:
        case GL_TEXTURE_CUBE_MAP_POSITIVE_Z:
        case GL_TEXTURE_CUBE_MAP:
            return GL_TEXTURE_BINDING_CUBE_MAP;
        case GL_TEXTURE_CUBE_MAP_ARRAY:
            return GL_TEXTURE_BINDING_CUBE_MAP_ARRAY;
        case GL_TEXTURE_BUFFER:
            return GL_TEXTURE_BUFFER_BINDING;
        default:
            return 0;
    }
}

static int inline nlevel(int size, int level) {
    if(size) {
        size>>=level;
        if(!size) size=1;
    }
    return size;
}

static bool trigger_texlevelparameter = false;

static bool check_texlevelparameter() {
    if(current_context->es31) return true;
    if(trigger_texlevelparameter) return false;
    printf("glGetTexLevelParameter* functions are not supported below OpenGL ES 3.1\n");
    trigger_texlevelparameter = true;
    return false;
}

static void proxy_getlevelparameter(GLenum target, GLint level, GLenum pname, GLint *params) {
    switch (pname) {
        case GL_TEXTURE_WIDTH:
            (*params) = nlevel(current_context->proxy_width, level);
            break;
        case GL_TEXTURE_HEIGHT:
            (*params) = nlevel(current_context->proxy_height, level);
            break;
        case GL_TEXTURE_INTERNAL_FORMAT:
            (*params) = current_context->proxy_intformat;
            break;
    }
}

void glGetTexLevelParameterfv(GLenum target, GLint level, GLenum pname, GLfloat *params) {
    if(!current_context) return;
    if(isProxyTexture(target)) {
        GLint param = 0;
        proxy_getlevelparameter(target, level, pname, &param);
        *params = (GLfloat) param;
        return;
    }
    if(!check_texlevelparameter()) return;
    es3_functions.glGetTexLevelParameterfv(target, level, pname, params);
}

void glGetTexLevelParameteriv(GLenum target, GLint level, GLenum pname, GLint *params) {
    if(!current_context) return;
    if (isProxyTexture(target)) {
        proxy_getlevelparameter(target, level, pname, params);
        return;
    }
    if(!check_texlevelparameter()) return;
    es3_functions.glGetTexLevelParameteriv(target, level, pname, params);

}

void glTexImage2D(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const GLvoid *data) {
    if(!current_context) return;
    if (isProxyTexture(target)) {
        current_context->proxy_width = ((width<<level)>current_context->maxTextureSize)?0:width;
        current_context->proxy_height = ((height<<level)>current_context->maxTextureSize)?0:height;
        current_context->proxy_intformat = internalformat;
        return;
    }

    // No data, just initialization
    if(data == NULL) {
        make_format_non_generic(&internalformat, &type, &format);
        pick_store_format(&internalformat, &type, &format);
        GLuint bound_texture = texcache_tracked_binding(target);
        if(bound_texture) texcache_record(bound_texture, level, internalformat);
        es3_functions.glTexImage2D(target, level, internalformat, width, height, border, format, type, data);
        return;
    }

    // See if we can send off the data straight into the texture
    GLenum ogtype = type, ogformat = format;
    bool trivially_generic = !make_format_non_generic(&internalformat, &type, &format);
    bool trivial_upload_params = !current_context->unpack.swap_bytes;
    if(trivial_upload_params && trivially_generic && is_unpack_compatible(internalformat, format, type)) {
        GLuint bound_texture = texcache_tracked_binding(target);
        if(bound_texture) texcache_record(bound_texture, level, internalformat);
        apply_unpack_state_to_hw(&current_context->unpack);
        es3_functions.glTexImage2D(target, level, internalformat, width, height, border, format, type, data);
        ltw_stats_count_upload((int64_t) width * height * 4);
        return;
    }

    // Otherwise, try converting
    pick_store_format(&internalformat, &type, &format);
    GLuint bound_texture = texcache_tracked_binding(target);
    if(bound_texture) texcache_record(bound_texture, level, internalformat);
    GLvoid* newdata = NULL;
    convert_texture2d(ogtype, ogformat, width, height, data, type, format, &newdata);
    if(newdata == NULL) {
        printf("LTW WARN: did not convert %x %x -> %x %x, initializing with no data\n", ogtype, ogformat, type, format);
        es3_functions.glTexImage2D(target, level, internalformat, width, height, 0, format, type, NULL);
    }else {
        apply_default_state_to_hw();
        es3_functions.glTexImage2D(target, level, internalformat, width, height, 0, format, type, newdata);
        free(newdata);
        ltw_stats_count_upload((int64_t) width * height * 4);
    }
}

// This is dumb but might be enough for our usecases
void glTexImage3D(GLenum target,
                  GLint level,
                  GLint internalformat,
                  GLsizei width,
                  GLsizei height,
                  GLsizei depth,
                  GLint border,
                  GLenum format,
                  GLenum type,
                  const GLvoid *data) {
    if (!current_context) return;
    apply_unpack_state_to_hw(&current_context->unpack);
    es3_functions.glTexImage3D(target, level, internalformat, width, height, depth, border, format,
                               type, data);
    if(data) ltw_stats_count_upload((int64_t) width * height * depth * 4);
}

void glTexSubImage3D(GLenum target,
                     GLint level,
                     GLint xoffset,
                     GLint yoffset,
                     GLint zoffset,
                     GLsizei width,
                     GLsizei height,
                     GLsizei depth,
                     GLenum format,
                     GLenum type,
                     const void * data) {
    if(!current_context) return;
    apply_unpack_state_to_hw(&current_context->unpack);
    es3_functions.glTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, type, data);
}

INTERNAL bool filter_params_integer(GLenum target, GLenum pname, GLint param) {
    return true;
}
INTERNAL bool filter_params_float(GLenum target, GLenum pname, GLfloat param) {
    if(pname == GL_TEXTURE_LOD_BIAS) {
        if(param != 0.0f) {
            static bool lodbias_trigger = false;
            if(!lodbias_trigger) {
                printf("LTW: setting GL_TEXTURE_LOD_BIAS to nondefault value not supported\n");
            }
        }
        return false;
    }
    return true;
}

static void remove_mipmaps(GLenum pname, GLint* param) {
    if(pname != GL_TEXTURE_MIN_FILTER) return;
    switch (*param) {
        case GL_NEAREST_MIPMAP_NEAREST:
        case GL_NEAREST_MIPMAP_LINEAR:
            *param = GL_NEAREST;
            break;
        case GL_LINEAR_MIPMAP_NEAREST:
        case GL_LINEAR_MIPMAP_LINEAR:
            *param = GL_LINEAR;
            break;
    }
}

static void make_depthtex_nearest(GLenum target, GLenum pname, GLint *param) {
    if(!current_context->es31) return;
    if(pname != GL_TEXTURE_MIN_FILTER && pname != GL_TEXTURE_MAG_FILTER) return;
    GLint depth_type = GL_NONE;
    GLuint bound_texture = texcache_tracked_binding(target);
    tex_desc_t* desc = bound_texture ? texcache_get(bound_texture, 0, true) : NULL;
    if(desc && desc->known_depth) {
        depth_type = desc->depth_type;
        ltw_stats_count_texcache_hit();
    }else {
        ltw_stats_count_texcache_miss();
        es3_functions.glGetTexLevelParameteriv(target, 0, GL_TEXTURE_DEPTH_TYPE, &depth_type);
        if(desc) {
            desc->depth_type = depth_type != GL_NONE;
            desc->known_depth = 1;
        }
    }
    if(depth_type != GL_NONE) {
        *param = GL_NEAREST;
    }
}

void glTexParameterf( 	GLenum target,
                         GLenum pname,
                         GLfloat param) {
    if(!current_context) return;
    if(!filter_params_integer(target, pname, (GLint) param)) return;
    if(!filter_params_float(target, pname, param)) return;
    es3_functions.glTexParameterf(target, pname, param);
}
void glTexParameteri( 	GLenum target,
                         GLenum pname,
                         GLint param) {
    if(!current_context) return;
    if(!filter_params_integer(target, pname, param)) return;
    if(!filter_params_float(target, pname, (GLfloat)param)) return;
    //remove_mipmaps(pname, &param);
    make_depthtex_nearest(target, pname, &param);
    es3_functions.glTexParameteri(target, pname, param);
}

void glTexParameterfv( 	GLenum target,
                          GLenum pname,
                          const GLfloat * params) {
    if(!current_context) return;
    if(!filter_params_integer(target, pname, (GLint)*params)) return;
    if(!filter_params_float(target, pname, *params)) return;
    es3_functions.glTexParameterfv(target, pname, params);
}
void glTexParameteriv( 	GLenum target,
                          GLenum pname,
                          const GLint * params) {
    if(!current_context) return;
    if(!filter_params_integer(target, pname, *params)) return;
    if(!filter_params_float(target, pname, (GLfloat)*params)) return;
    //remove_mipmaps(pname, params);
    make_depthtex_nearest(target, pname, params);
    es3_functions.glTexParameteriv(target, pname, params);
}
static bool trigger_gltexparameteri = false;
void glTexParameterIiv( 	GLenum target,
                           GLenum pname,
                           const GLint * params) {
    if(!current_context) return;
    if(pname != GL_TEXTURE_SWIZZLE_RGBA) {
        if(!trigger_gltexparameteri) {
            printf("LTW: glTexParameterIiv for parameters other than GL_TEXTURE_SWIZZLE_RGBA is not supported\n");
            trigger_gltexparameteri = true;
        }
        return;
    }
}

void glTexParameterIuiv( 	GLenum target,
                            GLenum pname,
                            const GLuint * params) {
    if(!current_context) return;
    if(pname != GL_TEXTURE_SWIZZLE_RGBA) {
        if(!trigger_gltexparameteri) {
            printf("LTW: glTexParameterIuiv for parameters other than GL_TEXTURE_SWIZZLE_RGBA is not supported\n");
            trigger_gltexparameteri = true;
        }
        return;
    }
}

void glRenderbufferStorage(	GLenum target,
                               GLenum internalformat,
                               GLsizei width,
                               GLsizei height) {
    if(!current_context) return;
    if(internalformat == GL_DEPTH_COMPONENT) internalformat = GL_DEPTH_COMPONENT16;
    es3_functions.glRenderbufferStorage(target, internalformat, width, height);
}

static bool never_flush_buffers;
static bool coherent_dynamic_storage;

void glBufferStorage(GLenum target,
                     GLsizeiptr size,
                     const void * data,
                     GLbitfield flags) {
    if(!current_context || !current_context->buffer_storage) return;
    // Enable coherence to make sure the buffers are synced without flushing.
    if(never_flush_buffers && ((flags & GL_MAP_PERSISTENT_BIT) != 0)) {
        flags |= GL_MAP_COHERENT_BIT;
    }
    // Force dynamic storage buffers to be coherent (for working around driver bugs)
    if(coherent_dynamic_storage && (flags & GL_DYNAMIC_STORAGE_BIT) != 0) {
        flags |= (GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT);
    }
    es3_functions.glBufferStorageEXT(target, size, data, flags);
}

void *glMapBufferRange( 	GLenum target,
                           GLintptr offset,
                           GLsizeiptr length,
                           GLbitfield access) {
    if(never_flush_buffers) access &= ~GL_MAP_FLUSH_EXPLICIT_BIT;
    return es3_functions.glMapBufferRange(target, offset, length, access);
}

void glFlushMappedBufferRange( 	GLenum target,
                                  GLintptr offset,
                                  GLsizeiptr length) {
    if(!never_flush_buffers) es3_functions.glFlushMappedBufferRange(target, offset, length);
}

const GLubyte* glGetStringi(GLenum name, GLuint index) {
    if(!current_context || name != GL_EXTENSIONS) return NULL;
    if(index >= current_context->nextras) {
        return es3_functions.glGetStringi(name, index - current_context->nextras);
    } else {
        return (const GLubyte*)current_context->extra_extensions_array[index];
    }
}

static char* gl_version;

const GLubyte* glGetString(GLenum name) {
    if(!current_context) return NULL;
    switch(name) {
        case GL_VERSION:
            if(!gl_version) {
                asprintf(&gl_version, GL_VERSION_STRING, gl_major, gl_minor);
            }
            return (const GLubyte*)gl_version;
        case GL_SHADING_LANGUAGE_VERSION:
            return (const GLubyte*)"4.60 LTW";
        case GL_VENDOR:
            return (const GLubyte*)"MojoLauncher";
        case GL_EXTENSIONS:
            if(current_context->extensions_string != NULL) return (const GLubyte*)current_context->extensions_string;
            return (const GLubyte*)es3_functions.glGetString(GL_EXTENSIONS);
        default:
            return es3_functions.glGetString(name);
    }
}

static bool debug = false;

void glEnable(GLenum cap) {
    if(!current_context) return;
    if(cap == GL_DEBUG_OUTPUT && !debug) return;
    es3_functions.glEnable(cap);
}

INTERNAL int get_buffer_index(GLenum buffer) {
    switch (buffer) {
        case GL_ARRAY_BUFFER: return 0;
        case GL_COPY_READ_BUFFER: return 1;
        case GL_COPY_WRITE_BUFFER: return 2;
        case GL_PIXEL_PACK_BUFFER: return 3;
        case GL_PIXEL_UNPACK_BUFFER: return 4;
        case GL_TRANSFORM_FEEDBACK_BUFFER: return 5;
        case GL_UNIFORM_BUFFER: return 6;
        case GL_SHADER_STORAGE_BUFFER: return 7;
        case GL_DRAW_INDIRECT_BUFFER: return 8;
        default: return -1;
    }
}

INTERNAL int get_base_buffer_index(GLenum buffer) {
    switch (buffer) {
        case GL_ATOMIC_COUNTER_BUFFER: return 0;
        case GL_SHADER_STORAGE_BUFFER: return 1;
        case GL_TRANSFORM_FEEDBACK_BUFFER: return 2;
        case GL_UNIFORM_BUFFER: return 3;
        default: return -1;
    }
}

INTERNAL GLenum get_base_buffer_enum(int buffer_index) {
    switch (buffer_index) {
        case 0: return GL_ATOMIC_COUNTER_BUFFER;
        case 1: return GL_SHADER_STORAGE_BUFFER;
        case 2: return GL_TRANSFORM_FEEDBACK_BUFFER;
        case 3: return GL_UNIFORM_BUFFER;
        default: return -1;
    }
}

void glBindBuffer(GLenum buffer, GLuint name) {
    if(!current_context) return;
    es3_functions.glBindBuffer(buffer, name);
    int buffer_index = get_buffer_index(buffer);
    if(buffer_index == -1) return;
    current_context->bound_buffers[buffer_index] = name;
}

static basebuffer_binding_t* set_basebuffer(GLenum target, GLuint index, GLuint buffer) {
    int buffer_mapindex = get_base_buffer_index(target);
    if(buffer_mapindex == -1) return NULL;
    if(!buffer) {
        basebuffer_binding_t *old_binding = unordered_map_remove(current_context->bound_basebuffers[buffer_mapindex], (void*)index);
        free(old_binding);
        return NULL;
    }else {
        basebuffer_binding_t *binding = unordered_map_get(current_context->bound_basebuffers[buffer_mapindex], (void*)index);
        if(binding == NULL) {
            binding = calloc(1, sizeof(basebuffer_binding_t));
            unordered_map_put(current_context->bound_basebuffers[buffer_mapindex], (void*)index, binding);
        }
        binding->index = index;
        binding->buffer = buffer;
        return binding;
    }
}

void glBindBufferBase(GLenum target, GLuint index, GLuint buffer) {
    if(!current_context) return;
    es3_functions.glBindBufferBase(target, index, buffer);
    basebuffer_binding_t * binding = set_basebuffer(target, index, buffer);
    if(!binding) return;
    binding->ranged = false;
}

void glBindBufferRange(GLenum target, GLuint index, GLuint buffer, GLintptr offset, GLsizeiptr size) {
    if(!current_context) return;
    es3_functions.glBindBufferRange(target, index, buffer, offset, size);
    basebuffer_binding_t * binding = set_basebuffer(target, index, buffer);
    if(!binding) return;
    binding->ranged = true;
    binding->size = size;
    binding->offset = offset;
}

void glUseProgram(GLuint program) {
    if(!current_context) return;
    es3_functions.glUseProgram(program);
    current_context->program = program;
}

void glGetIntegerv(GLenum pname, GLint* data) {
    if(!current_context) return;
    switch (pname) {
        case GL_MAJOR_VERSION:
            *data = (GLint) gl_major;
            return;
        case GL_MINOR_VERSION:
            *data = (GLint) gl_minor;
            return;
        case GL_NUM_EXTENSIONS:
            es3_functions.glGetIntegerv(pname, data);
            (*data) += current_context->nextras;
            printf("GL_NUM_EXTENSIONS: %i\n", (*data));
            return;
        case GL_MAX_COLOR_ATTACHMENTS:
            *data = MAX_FBTARGETS;
            return;
        case GL_MAX_DRAW_BUFFERS:
            *data = current_context->max_drawbuffers;
            return;
        case GL_CONTEXT_FLAGS:
            // You literally just can't enable robustness or debugging in GLFW
            *data = GL_CONTEXT_FLAG_FORWARD_COMPATIBLE_BIT;
            return;
		case GL_CONTEXT_PROFILE_MASK:
			// LTW is always core profile
			*data = GL_CONTEXT_CORE_PROFILE_BIT;
			return;
        default:
            es3_functions.glGetIntegerv(pname, data);
    }
}

void glDepthRange(GLdouble nearVal,
                  GLdouble farVal) {
    if(!current_context) return;
    es3_functions.glDepthRangef((GLfloat)nearVal, (GLfloat)farVal);
}

void glDeleteTextures(GLsizei n, const GLuint *textures) {
    if(!current_context) return;
    for(GLsizei i = 0; i < n; i++) {
        texcache_invalidate(textures[i]);
    }
    es3_functions.glDeleteTextures(n, textures);
}

void glBindTexture(GLenum target, GLuint texture) {
    if(!current_context) return;
    es3_functions.glBindTexture(target, texture);
    texcache_track_binding(target, texture);
}

static bool buf_tex_trigger = false;

void glTexBuffer(GLenum target, GLenum internalFormat, GLuint buffer) {
    if(!current_context) return;
    if(current_context->es32) es3_functions.glTexBuffer(target, internalFormat, buffer);
    else if(current_context->buffer_texture_ext) es3_functions.glTexBufferEXT(target, internalFormat, buffer);
    else if(!buf_tex_trigger) {
        buf_tex_trigger = true;
        printf("LTW: Buffer textures aren't supported on your device\n");
    }
}

void glTexBufferARB(GLenum target, GLenum internalFormat, GLuint buffer) {
    glTexBuffer(target, internalFormat, buffer);
}

void glTexBufferRange(GLenum target, GLenum internalFormat, GLuint buffer, GLintptr offset, GLsizeiptr size) {
    if(!current_context) return;
    if(current_context->es32) es3_functions.glTexBufferRange(target, internalFormat, buffer, offset, size);
    else if(current_context->buffer_texture_ext) es3_functions.glTexBufferRangeEXT(target, internalFormat, buffer, offset, size);
    else if(!buf_tex_trigger) {
        buf_tex_trigger = true;
        printf("LTW: Buffer textures aren't supported on your device\n");
    }
}

void glTexBufferRangeARB(GLenum target, GLenum internalFormat, GLuint buffer, GLintptr offset, GLsizeiptr size) {
    glTexBufferRange(target, internalFormat, buffer, offset, size);
}

void glClearTexImage(GLuint texture,
                     GLint level,
                     GLenum format,
                     GLenum type,
                     const void * data) {
    if(!current_context) return;
    static const GLint zero_clear_color[4] = { 0, 0, 0, 0 };
    if(!data) data = zero_clear_color;
    if(current_context->clear_texture) {
        es3_functions.glClearTexImageEXT(texture, level, format, type, data);
        return;
    }
    framebuffer_copier_t* copier = &current_context->framebuffer_copier;
    if(!copier->ready) return;

    es3_functions.glBindFramebuffer(GL_DRAW_FRAMEBUFFER, copier->tempfb);
    es3_functions.glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, level);
    es3_functions.glClearBufferiv(GL_COLOR, 0, data);
    es3_functions.glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, 0, 0);
    es3_functions.glBindFramebuffer(GL_DRAW_FRAMEBUFFER, current_context->draw_framebuffer);
}

void glClearTexImageARB(GLuint texture, GLint level, GLenum format, GLenum type, const void * data) {
    glClearTexImage(texture, level, format, type, data);
}

// TODO: implement this
void glClearTexSubImage(uint texture, int level,
                      int xoffset, int yoffset, int zoffset,
                      GLsizei width, GLsizei height, GLsizei depth,
                      GLenum format, GLenum type,
                      const void * data) {
    static const GLint zero_clear_color[4] = { 0, 0, 0, 0 };
    if(!data) data = zero_clear_color;
    if(current_context && current_context->clear_texture) {
        es3_functions.glClearTexSubImageEXT(texture, level, xoffset, yoffset, zoffset, width, height, depth, format, type, data);
        return;
    }
    static bool user_warned = false;
    if(!user_warned) {
        printf("LTW: glClearTexSubImage emulation is currently not supported\n");
        user_warned = true;
    }
}

void glClearTexSubImageARB(uint texture, int level,
                        int xoffset, int yoffset, int zoffset,
                        GLsizei width, GLsizei height, GLsizei depth,
                        GLenum format, GLenum type,
                        const void * data) {
    glClearTexSubImage(texture, level, xoffset, yoffset, zoffset, width, height, depth, format, type, data);
}

static bool noerror;

__attribute((constructor)) void init_noerror() {
    noerror = env_istrue("LIBGL_NOERROR");
    debug = env_istrue("LTW_DEBUG");
    never_flush_buffers = env_istrue_d("LTW_NEVER_FLUSH_BUFFERS", true);
    coherent_dynamic_storage = env_istrue_d("LTW_COHERENT_DYNAMIC_STORAGE", true);
    bool version_overriden = extract_gl_version(getenv("MESA_GL_VERSION_OVERRIDE"));
    if(version_overriden) printf("LTW will override exposed OpenGL version to %u.%u\n", gl_major, gl_minor);
    if(!noerror) printf("LTW will NOT ignore GL errors. This may break mods, consider yourself warned.\n");
    if(coherent_dynamic_storage) printf("LTW will force dynamic storage buffers to be coherent.\n");
    if(debug) printf("LTW will allow GL_DEBUG_OUTPUT to be enabled. Expect massive logs.\n");
    if(never_flush_buffers) printf("LTW will prevent all explicit buffer flushes.\n");
}

GLenum glGetError() {
    if(noerror) return 0;
    else return es3_functions.glGetError();
}

void glDebugMessageControl( 	GLenum source,
                               GLenum type,
                               GLenum severity,
                               GLsizei count,
                               const GLuint *ids,
                               GLboolean enabled) {
    //STUB
}

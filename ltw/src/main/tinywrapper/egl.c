/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */
#include "egl.h"
#include "unordered_map/int_hash.h"
#include "string_utils.h"
#include "env.h"
#include <EGL/eglext.h>
#include <string.h>

thread_local context_t *current_context;
unordered_map* context_map;

EGLContext (*host_eglCreateContext)(EGLDisplay dpy, EGLConfig config, EGLContext share_context, const EGLint *attrib_list);
EGLBoolean (*host_eglDestroyContext)(EGLDisplay dpy, EGLContext ctx);
EGLBoolean (*host_eglMakeCurrent) (EGLDisplay dpy, EGLSurface draw, EGLSurface read, EGLContext ctx);
EGLBoolean (*host_eglBindAPI) (EGLenum api);
EGLBoolean (*host_eglChooseConfig) (EGLDisplay dpy, EGLint const * attrib_list, EGLConfig * configs, EGLint config_size, EGLint * num_config);
EGLBoolean (*host_eglGetConfigAttrib) (EGLDisplay dpy, EGLConfig config, EGLint attr, EGLint * value);
EGLSurface (*host_eglCreateWindowSurface) (EGLDisplay dpy, EGLConfig config, EGLNativeWindowType win, const EGLint *attrib_list);
EGLBoolean (*host_eglSwapBuffers) (EGLDisplay dpy, EGLSurface surf);

void init_egl() {
    context_map = alloc_intmap();

#define HOST_LOAD(name) host_##name = (__typeof__(host_##name)) host_eglGetProcAddress(#name)

    HOST_LOAD(eglCreateContext);
    HOST_LOAD(eglDestroyContext);
    HOST_LOAD(eglMakeCurrent);
    HOST_LOAD(eglBindAPI);
    HOST_LOAD(eglChooseConfig);
    HOST_LOAD(eglGetConfigAttrib);
    HOST_LOAD(eglCreateWindowSurface);
    HOST_LOAD(eglSwapBuffers);

#undef HOST_LOAD
}

static bool init_context(context_t* tw_context) {
    tw_context->shader_map = alloc_intmap_safe();
    if(!tw_context->shader_map) goto fail;
    tw_context->framebuffer_map = alloc_intmap_safe();
    if(!tw_context->framebuffer_map) goto fail_dealloc;
    tw_context->program_map = alloc_intmap_safe();
    if(!tw_context->program_map) goto fail_dealloc;
    for(int i = 0; i < MAX_BOUND_BASEBUFFERS; i++) {
        unordered_map *map = alloc_intmap_safe();
        if(!map) goto fail_dealloc;
        tw_context->bound_basebuffers[i] = map;
    }
    tw_context->unpack.alignment = 4;
    return true;

    fail_dealloc:
    for(int i = 0; i < MAX_BOUND_BASEBUFFERS; i++) {
        unordered_map *map = tw_context->bound_basebuffers[i];
        if(map) unordered_map_free(map);
    }
    if(tw_context->shader_map)
        unordered_map_free(tw_context->shader_map);
    if(tw_context->framebuffer_map)
        unordered_map_free(tw_context->framebuffer_map);
    if(tw_context->program_map)
        unordered_map_free(tw_context->program_map);
    fail:
    return false;
}

static void free_context(context_t* tw_context) {
    unordered_map_free(tw_context->shader_map);
    unordered_map_free(tw_context->program_map);
    unordered_map_free(tw_context->framebuffer_map);
    if(tw_context->extensions_string != NULL) free(tw_context->extensions_string);
    if(tw_context->nextras != 0 && tw_context->extra_extensions_array != NULL) {
        for(int i = 0; i < tw_context->nextras; i++) {
            free((tw_context->extra_extensions_array[i]));
        }
        free(tw_context->extra_extensions_array);
    }
}

void init_extra_extensions(context_t* context, int* length) {
    const char* es_extensions = (const char*)es3_functions.glGetString(GL_EXTENSIONS);
    *length = (int)strlen(es_extensions);
    context->extensions_string = malloc(*length + 1);
    memcpy(context->extensions_string, es_extensions, *length+1);
}

void add_extra_extension(context_t* context, int* length, const char* extension)  {
    size_t extension_len = strlen(extension);

    char str_append_extension[extension_len + 2];
    memcpy(str_append_extension, extension, extension_len);
    str_append_extension[extension_len] = ' ';
    str_append_extension[extension_len + 1] = 0;
    context->extensions_string = gl4es_append(context->extensions_string, length, str_append_extension);

    size_t extension_idx = context->nextras++;
    context->extra_extensions_array = realloc(context->extra_extensions_array, sizeof(char*)*context->nextras);
    char* extra_extension = malloc(extension_len + 1);
    strncpy(extra_extension, extension, extension_len + 1);
    context->extra_extensions_array[extension_idx] = extra_extension;
}

void fin_extra_extensions(context_t* context, int length) {
    if(context->extensions_string[length-2] != ' ') return;
    char* orig_string = context->extensions_string;
    context->extensions_string = realloc(context->extensions_string, length - 1);
    if(context->extensions_string == NULL) {
        free(orig_string);
        return;
    }
    context->extensions_string[length-2] = 0;
}

void build_extension_string(context_t* context) {
    int length;
    init_extra_extensions(context, &length);
    if(context->buffer_storage) {
        if(!env_istrue("LTW_HIDE_BUFFER_STORAGE"))
            add_extra_extension(context, &length, "GL_ARB_buffer_storage");
        else printf("LTW: The buffer storage extension is hidden.\n");
    }
    if(context->buffer_texture_ext || context->es32) {
        add_extra_extension(context, &length, "GL_ARB_texture_buffer_object");
    }
    add_extra_extension(context, &length, "GL_ARB_draw_elements_base_vertex");
    // Required by Iris. Indexed variants are available since ES3.2 or with OES/EXT_draw_buffers_indexed extensions
    if(context->blending.available)
        add_extra_extension(context, &length, "GL_ARB_draw_buffers_blend");
    add_extra_extension(context, &length, "GL_ARB_clear_texture");
    // Used by Minecraft for the GPU usage counter (see Blaze3D TimerQuery)
    add_extra_extension(context, &length, "GL_ARB_timer_query");
    if(context->multidraw_indirect) {
        add_extra_extension(context, &length, "GL_ARB_draw_indirect"); // Well, duh, we already should support it
        add_extra_extension(context, &length, "GL_ARB_multi_draw_indirect");
    }
    // Additionally required by Minecraft for multidraw indirect rendering path
    // Only ANGLE exposes this extension from what I know
    if(context->base_instance) {
        add_extra_extension(context, &length, "GL_ARB_base_instance");
    }
    // Used by Minecraft for the GPU usage counter
    if(context->timer_query)
        add_extra_extension(context, &length, "GL_ARB_timer_query");
    // Compute shaders are ES3.1+. No reason to support older devices
    if(context->es31) {
        add_extra_extension(context, &length, "GL_ARB_shader_image_load_store");
        // Do we even implement enough features for it?
        add_extra_extension(context, &length, "GL_ARB_shader_storage_buffer_object");
        add_extra_extension(context, &length, "GL_ARB_compute_shader");
    }
    // More extensions are possible, but will need way more wraps and tracking.
    fin_extra_extensions(context, length);
}

static void find_esversion(context_t* context) {
    const char* version = (const char*) es3_functions.glGetString(GL_VERSION);
    const char* shader_version = (const char*) es3_functions.glGetString(GL_SHADING_LANGUAGE_VERSION);

    int esmajor = 0, esminor = 0, shadermajor = 3, shaderminor = 0;
    sscanf(version, " OpenGL ES %i.%i", &esmajor, &esminor);
    sscanf(shader_version, " OpenGL ES GLSL ES %i.%i", &shadermajor, &shaderminor);
    context->shader_version = shadermajor * 100 + shaderminor;
    printf("LTW: Running on OpenGL ES %i.%i with ESSL %i\n", esmajor, esminor, context->shader_version);
    if(esmajor == 0 && esminor == 0) goto fail;
    if(esmajor < 3 || context->shader_version < 300) {
        printf("Unsupported OpenGL ES version. This will cause you problems down the line.\n");
        return;
    }
    if(esmajor == 3) {
        context->es31 = esminor >= 1;
        context->es32 = esminor >= 2;
    }else if(esmajor > 3) {
        context->es32 = context->es31 = true;
    }

    const char* extensions = (const char*) es3_functions.glGetString(GL_EXTENSIONS);
    if(strstr(extensions, "GL_EXT_buffer_storage")) context->buffer_storage = true;
    if(strstr(extensions, "GL_EXT_texture_buffer")) context->buffer_texture_ext = true;
    if(strstr(extensions, "GL_EXT_multi_draw_indirect")) context->multidraw_indirect = true;
    if(strstr(extensions, "GL_EXT_base_instance")) context->base_instance = true;
    if(strstr(extensions, "GL_EXT_clear_texture")) context->clear_texture = true;

    // EXT_disjoint_timer_query provides accurate int64 timer queries
    // on Core Profile it's ARB_timer_query instead
    // This enables real time queries via mentioned extension, otherwise faked ones are used (see query.c)
    if(strstr(extensions, "GL_EXT_disjoint_timer_query") || env_istrue_d("LTW_ENABLE_TIMER_QUERY", false)) context->timer_query = true;

    bool basevertex_oes = strstr(extensions, "GL_OES_draw_elements_base_vertex");
    bool basevertex_ext = strstr(extensions, "GL_EXT_draw_elements_base_vertex");
    if(context->es32) context->drawelementsbasevertex = es3_functions.glDrawElementsBaseVertex;
    else if(basevertex_oes) context->drawelementsbasevertex = es3_functions.glDrawElementsBaseVertexOES;
    else if(basevertex_ext) context->drawelementsbasevertex = es3_functions.glDrawElementsBaseVertexEXT;
    else context->drawelementsbasevertex = NULL;

    bool drawbuffersi_oes = strstr(extensions, "GL_OES_draw_buffers_indexed");
    bool drawbuffersi_ext = strstr(extensions, "GL_EXT_draw_buffers_indexed");
    blending_functions_t* blend = &context->blending;
    blend->available = true;
#define SET_FUNC(type) \
    blend->blendequationi = es3_functions.glBlendEquationi ## type; \
    blend->blendequationseparatei = es3_functions.glBlendEquationSeparatei ## type; \
    blend->blendfunci = es3_functions.glBlendFunci ## type; \
    blend->blendfuncseparatei = es3_functions.glBlendFuncSeparatei ## type; \
    blend->colormaski = es3_functions.glColorMaski ## type; \

    if(context->es32){
        SET_FUNC()
    }
    else if(drawbuffersi_oes){
        SET_FUNC(OES)
    }
    else if(drawbuffersi_ext){
        SET_FUNC(EXT)
    }
    else {
        blend->available = false;
    }
#undef SET_FUNC
    build_extension_string(context);

    return;
    fail:
    printf("LTW: Failed to detect OpenGL ES version");
}

void basevertex_init(context_t* context);
void buffer_copier_init(context_t* context);
static void init_incontext(context_t* tw_context) {
    es3_functions.glGetIntegerv(GL_MAX_TEXTURE_SIZE, &tw_context->maxTextureSize);
    es3_functions.glGetIntegerv(GL_MAX_DRAW_BUFFERS, &tw_context->max_drawbuffers);
    es3_functions.glGetIntegerv(GL_NUM_EXTENSIONS, &tw_context->nextensions_es);
    if(tw_context->max_drawbuffers > MAX_DRAWBUFFERS) {
        tw_context->max_drawbuffers = MAX_DRAWBUFFERS;
    }

    find_esversion(tw_context);

    basevertex_init(tw_context);
    buffer_copier_init(tw_context);
    es3_functions.glGenBuffers(1, &tw_context->multidraw_element_buffer);
}

typedef struct {
    EGLint debug;
    EGLint robust;
    EGLint notif_strategy;
} ltw_contextattrs;

bool get_context_host_attribs(const EGLint* attrib_list, ltw_contextattrs* attrs) {
    EGLint major = 1, minor = 0, profile = 0, fc = 0;
    EGLint fc_set = 0, debug_set = 0, robust_set = 0;

    const EGLint all_context_flags = EGL_CONTEXT_OPENGL_DEBUG_BIT_KHR | EGL_CONTEXT_OPENGL_FORWARD_COMPATIBLE_BIT_KHR | EGL_CONTEXT_OPENGL_ROBUST_ACCESS_BIT_KHR;

#define SET_NON_CONFLICTING(var, trace, value) { \
    if((trace) && (var) != (value)) { \
        printf("LTW: not creating context: conflicting value for " #var "\n"); \
        return false;                                            \
    } else {                                   \
        (var) = value;                         \
        (trace) = 1;                           \
    } } \

    for(EGLint i = 0; attrib_list[i] != EGL_NONE; i += 2) {
        EGLint attr_value = attrib_list[i + 1];
        switch (attrib_list[i]) {
            case EGL_CONTEXT_MAJOR_VERSION: major = attr_value; break;
            case EGL_CONTEXT_MINOR_VERSION: minor = attr_value; break;
            case EGL_CONTEXT_OPENGL_PROFILE_MASK: profile = attr_value; break;
            case EGL_CONTEXT_FLAGS_KHR:
                if((attr_value & ~all_context_flags) != 0) {
                    printf("LTW: not creating context: illegal context flags %x\n", (int) attr_value);
                    return false;
                }
                if(attr_value & EGL_CONTEXT_OPENGL_DEBUG_BIT_KHR) SET_NON_CONFLICTING(attrs->debug, debug_set, EGL_TRUE);
                if(attr_value & EGL_CONTEXT_OPENGL_FORWARD_COMPATIBLE_BIT_KHR) SET_NON_CONFLICTING(fc, fc_set, EGL_TRUE);
                if(attr_value & EGL_CONTEXT_OPENGL_ROBUST_ACCESS_BIT_KHR) SET_NON_CONFLICTING(attrs->robust, robust_set, EGL_TRUE);
                break;
            case EGL_CONTEXT_OPENGL_FORWARD_COMPATIBLE: SET_NON_CONFLICTING(fc, fc_set, attr_value); break;
            case EGL_CONTEXT_OPENGL_DEBUG: SET_NON_CONFLICTING(attrs->debug, debug_set, attr_value); break;
            case EGL_CONTEXT_OPENGL_ROBUST_ACCESS: SET_NON_CONFLICTING(attrs->robust, robust_set, attr_value); break;
            case EGL_CONTEXT_OPENGL_RESET_NOTIFICATION_STRATEGY: attrs->notif_strategy = attr_value; break;
            default:
                printf("LTW: not creating context: unknown attrib %x\n", (int) attrib_list[i]);
                break;
        }
    }

    bool version_wrong = major > 4 || minor < 0 || (major == 4 && minor > 6) || (major == 3 && minor > 3);

    if(version_wrong) return false;

    bool version_too_old = major < 3;
    bool version_requires_fc = major == 3 && minor < 2;
    bool version_requires_core = (major == 3 && minor >= 2) || major > 3;
    bool version_core_only = profile == EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT;

    if(version_too_old || (version_requires_fc && !fc) || (version_requires_core && !version_core_only)) {
        printf("LTW: not creating context: only GL 3.0+ FC/GL 3.2+ Core Profile is supported (requested OpenGL %i.%i fc:%i, core:%i)\n",
               (int) major, (int) minor, (int) fc, (int) version_core_only);
        return false;
    }
    return true;
}

EGLSurface eglCreateWindowSurface(EGLDisplay dpy, EGLConfig config, EGLNativeWindowType win, const EGLint *attrib_list) {
    if(attrib_list == NULL) return host_eglCreateWindowSurface(dpy, config, win, attrib_list);

    EGLint attr_count;
    for(attr_count = 0;;attr_count += 2)
        if(attrib_list[attr_count] == EGL_NONE) break;

    EGLint new_attribs[attr_count + 1];

    EGLint dst = 0;
    for(EGLint src = 0;;src += 2) {
        EGLint attr = attrib_list[src];
        if(attr == EGL_NONE) break;
        EGLint attr_val = attrib_list[src + 1];

        // MC explicitly enables an sRGB surface without enabling sRGB with glEnable, which does nothing
        // on desktop but breaks GLES
        if(attr == EGL_GL_COLORSPACE && (attr_val == EGL_GL_COLORSPACE_SRGB || attr_val == EGL_GL_COLORSPACE_LINEAR)) continue;

        new_attribs[dst++] = attr;
        new_attribs[dst++] = attr_val;
    }

    new_attribs[dst] = EGL_NONE;

    return host_eglCreateWindowSurface(dpy, config, win, new_attribs);
}

EGLContext eglCreateContext(EGLDisplay dpy, EGLConfig config, EGLContext share_context, const EGLint *attrib_list) {
    ltw_contextattrs attrs = {
            .debug = EGL_FALSE,
            .notif_strategy = EGL_NO_RESET_NOTIFICATION,
            .robust = EGL_FALSE
    };

    if(attrib_list == NULL || !get_context_host_attribs(attrib_list, &attrs))
        return EGL_NO_CONTEXT;

    EGLint last_unpopulated_id = 4;
    EGLint ltw_attribs[] = {
            EGL_CONTEXT_MAJOR_VERSION, 3,
            EGL_CONTEXT_MINOR_VERSION, 2,
            EGL_NONE, EGL_NONE,
            EGL_NONE, EGL_NONE,
            EGL_NONE, EGL_NONE,
            EGL_NONE
    };
    EGLint *minor_version_attrib = &ltw_attribs[3];

#define ADD_ATTRIB(name, var, default)     \
if(attrs.var != default) { \
    ltw_attribs[last_unpopulated_id++] = name; \
    ltw_attribs[last_unpopulated_id++] = attrs.var; \
}
    ADD_ATTRIB(EGL_CONTEXT_OPENGL_DEBUG, debug, EGL_FALSE)
    ADD_ATTRIB(EGL_CONTEXT_OPENGL_ROBUST_ACCESS, robust, EGL_FALSE)
    ADD_ATTRIB(EGL_CONTEXT_OPENGL_RESET_NOTIFICATION_STRATEGY, notif_strategy, EGL_NO_RESET_NOTIFICATION)
#undef ADD_ATTRIB

    EGLContext phys_context = EGL_NO_CONTEXT;
    while(phys_context == EGL_NO_CONTEXT && *minor_version_attrib >= 0) {
        printf("LTW: trying OpenGL ES 3.%i\n", *minor_version_attrib);
        phys_context = host_eglCreateContext(dpy, config, share_context, ltw_attribs);
        (*minor_version_attrib) -= 1;
    }
    if(phys_context == EGL_NO_CONTEXT) return phys_context;


    context_t* tw_context = calloc(1, sizeof(context_t));
    if(tw_context == NULL || !init_context(tw_context)) {
        if(tw_context) free(tw_context);
        host_eglDestroyContext(dpy, phys_context);
        return EGL_NO_CONTEXT;
    }
    unordered_map_put(context_map, phys_context, tw_context);
    return phys_context;
}

EGLBoolean eglDestroyContext (EGLDisplay dpy, EGLContext ctx) {
    if(!host_eglDestroyContext(dpy, ctx)) return EGL_FALSE;
    context_t* old_ctx = unordered_map_remove(context_map, ctx);
    free_context(old_ctx);
    free(old_ctx);
    return EGL_TRUE;
}

EGLBoolean eglMakeCurrent (EGLDisplay dpy, EGLSurface draw, EGLSurface read, EGLContext ctx) {
    if(!host_eglMakeCurrent(dpy, draw, read, ctx)) return EGL_FALSE;
    if(ctx == EGL_NO_CONTEXT) {
        current_context = NULL;
        return EGL_TRUE;
    }
    context_t* tw_context = unordered_map_get(context_map, ctx);
    if(tw_context == NULL) {
        printf("TinywrapperEGL: Failed to find context %p\n", ctx);
        abort();
    }
    if(!tw_context->context_rdy) {
        init_incontext(tw_context);
        tw_context->context_rdy = true;
    }
    current_context = tw_context;
    return EGL_TRUE;
}

EGLBoolean eglBindAPI (EGLenum api) {
    // We always use GLES context
    return host_eglBindAPI(EGL_OPENGL_ES_API);
}

EGLBoolean eglChooseConfig (EGLDisplay dpy, EGLint const * attrib_list, EGLConfig * configs, EGLint config_size, EGLint * num_config) {
    EGLint config_len = 0;
    EGLint config_required_entries = 1;

    for(config_len = 0;; config_len += 2) {
        EGLint config_entry = attrib_list[config_len];
        if(config_entry == EGL_NONE) break;
        if(config_entry == EGL_RENDERABLE_TYPE) config_required_entries -= 1;
    }

    EGLint new_attribs[config_len + (config_required_entries * 2) + 1];
    EGLint confid;
    for(confid = 0; confid < config_len; confid += 2) {
        EGLint config_param = attrib_list[confid];
        if(config_param == EGL_NONE) break;
        new_attribs[confid] = config_param;

        EGLint config_value = attrib_list[confid + 1];
        switch (config_param) {
            case EGL_CONFORMANT:
            case EGL_RENDERABLE_TYPE:
                config_value = EGL_OPENGL_ES3_BIT;
                break;
        }
        new_attribs[confid + 1] = config_value;
    }

    if(config_required_entries > 0) {
        new_attribs[confid++] = EGL_RENDERABLE_TYPE;
        new_attribs[confid++] = EGL_OPENGL_ES3_BIT;
        config_required_entries -= 1;
    }

    new_attribs[confid] = EGL_NONE;

    return host_eglChooseConfig(dpy, new_attribs, configs, config_size, num_config);
}

EGLBoolean eglGetConfigAttrib (EGLDisplay dpy, EGLConfig config, EGLint attr, EGLint * value) {
    if(!host_eglGetConfigAttrib(dpy, config, attr, value)) return false;
    switch(attr) {
        case EGL_RENDERABLE_TYPE:
        case EGL_CONFORMANT:
            if(((*value) & EGL_OPENGL_ES3_BIT) == EGL_OPENGL_ES3_BIT) {
                *value = EGL_OPENGL_BIT;
            } else {
                *value = 0;
            }
    }
    return true;
}

#if defined(__aarch64__)
__attribute__((naked)) EGLBoolean eglSwapBuffers(EGLDisplay dpy, EGLSurface surf) {
    __asm__ volatile (
            "adrp x16, host_eglSwapBuffers\n"
            "ldr x16, [x16, :lo12:host_eglSwapBuffers]\n"
            "br x16\n"
            );
#elif defined(__x86_64__)
__attribute__((naked)) EGLBoolean eglSwapBuffers(EGLDisplay dpy, EGLSurface surf) {
    __asm__ volatile (
            "jmp *host_eglSwapBuffers(%rip)\n"
            );
#else
EGLBoolean eglSwapBuffers(EGLDisplay dpy, EGLSurface surf) {
    return host_eglSwapBuffers(dpy, surf);
#endif
}

#define EGL_WRAPPER(ret, name, params, args) \
    ret (*host_##name) params; \
    EGLAPI ret EGLAPIENTRY name params { \
        if (host_##name == NULL) { \
            host_##name = (ret (*) params) host_eglGetProcAddress(#name); \
            if (host_##name == NULL) host_##name = (ret (*) params) resolve_stub(#name); \
        } \
        return host_##name args; \
    }

#define EGL_WRAPPER_VOID(name, params, args) \
    void (*host_##name) params; \
    EGLAPI void EGLAPIENTRY name params { \
        if (host_##name == NULL) { \
            host_##name = (void (*) params) host_eglGetProcAddress(#name); \
            if (host_##name == NULL) host_##name = (void (*) params) resolve_stub(#name); \
        } \
        host_##name args; \
    }

#include "egl_entrypoints.h"

#undef EGL_WRAPPER
#undef EGL_WRAPPER_VOID





# Large Thin Wrapper
A thin OpenGL core-to-OpenGL ES wrapper, primarily intended for running Minecraft.

## Building

### Android

`./gradlew :ltw:assembleRelease`

After completion, an AAR with native libraries will be available in `ltw/build/outputs/aar/ltw-release.aar`

An installable test APK (demo app) can be built with `./gradlew :wrapper:assembleRelease`.

A renderer plugin APK for launchers (ZalithLauncher 2, FCL, Zenith and other
FCL/Pojav-based launchers) can be built with `./gradlew :renderer-plugin:assembleRelease`.
Install the APK; the launcher then lists `LTW Renderer` in its renderer settings.
The plugin registers itself through the `fclPlugin_V2` / `fclPlugin` manifest
metadata and ships `libltw.so` for all four ABIs.

#### Release signing (CI)

The `Build LTW APK` workflow signs with the debug key by default. To sign with
your own key, add these repository secrets; the keystore never leaves secrets
storage:

* `LTW_KEYSTORE_BASE64` - your keystore, base64-encoded (`base64 -w0 keystore.jks`)
* `LTW_KEYSTORE_PASSWORD` - keystore password
* `LTW_KEY_ALIAS` - key alias
* `LTW_KEY_PASSWORD` - key password (optional, falls back to the keystore password)

### Linux
```
cd ltw/src/main/tinywrapper
cmake -S . -B build
cmake --build build
```

`libltw.so` will be available in the `build` directory.

### macOS/iOS

Not supported yet fully. See the `feat/darwin` branch.

### Windows

Unsupported and no plans for now, though, it's possible in theory.

## Usage

LTW wraps the system (or user-specified, see the `LIBGL_EGL` env variable) EGL library and intercepts `eglGetProcAddress`. The application must use this function provider to resolve OpenGL functions.  
In this case you can just load `libltw.so` instead of `libEGL.so`.

LTW does not support context wrapping yet, so you must create an OpenGL ES context. Then it's possible to use Core profile functions as usual.

GLX or WGL are not supported.

#### Environment variables

LTW has few environment variables to control the behaviour:

* `LIBGL_EGL` - Allows specifying EGL library to use. For e.g. `LIBGL_EGL=libEGL_angle.so` allows using ANGLE instead of the system driver given it's present in the linker path.
* `LIBGL_NOERROR` - Silences glGetError(). This makes possible to workaround some errors coming from the non-conformant OpenGL implementation. Off by default
* `LTW_DEBUG` - Enables OpenGL debug output. Off by default.
* `MESA_GL_VERSION_OVERRIDE` - overrides exposed OpenGL version (3.3 by default). Does not automatically give higher API functions, but allows to bypass some trivial checks. Has the same variable name as Mesa to simplify things.
* `LTW_COHERENT_DYNAMIC_STORAGE` - Forces dynamic storage buffers to be coherent. On by default.
* `LTW_NEVER_FLUSH_BUFFERS` - Forces skipping explicit buffer flushes. On by default.
* `LTW_HIDE_BUFFER_STORAGE` - Hides the `GL_ARB_buffer_storage` extension. Off by default.
* `LTW_ENABLE_TIMER_QUERY` - enables fake timer queries if the host does not support `GL_EXT_disjoint_timer_query`. Off by default.
* `LTW_SHADERCONV_CHECKNAN` - Forces `glsl_optimizer` to print NaN checks in converted shaders. This may fix issues with some shaderpacks with the cost of worse performance. Off by default.
* `LTW_STATS` - Prints FPS, frame-time min/avg/max, LTW-handled draw call, stream-ring, texture-cache, drawBuffers-cache and texture upload counters every 5 seconds. Off by default. Note that draw calls issued straight to the driver (plain `glDrawArrays`/`glDrawElements`) are not counted.
* `LTW_STATS_INTERVAL` - Summary window length in seconds for `LTW_STATS` (1-3600, default 5).
* `LTW_GLERROR_WATCH` - Drains `glGetError()` once per frame at swap time, counts pending errors and reports the last error code in the stats summary. Opt-in bug-hunting aid; off by default since draining the error flag is visible to the app.
* `LTW_TELEMETRY` - Enables the telemetry subsystem: 1024-frame ring of frame times, 1%/0.1% low FPS, stability score, bottleneck label and event log, written as JSON by a background thread. Completely inert (no thread, no writes, one bool check per frame) unless set to 1.
* `LTW_BASE_DIR` - Base directory for the fixed LTW layout (default `/storage/emulated/0/LTW`): `<base>/telemetry/` for session files, `<base>/logs/` for the rotating `ltw.log`, and `<base>/ltw.conf` for config. Directories are created on startup if missing.
* `ltw.conf` - Key=value config file at `<base>/ltw.conf` (comments start with `#`). Primary config source: it wins over env vars. If missing, LTW creates a default (`telemetry=1`, or `telemetry=0` when `LTW_TELEMETRY=0` is set). Currently the only key is `telemetry`.
* `LTW_TELEMETRY_FILE` - Output path override for the telemetry JSON (default `<base>/telemetry/telemetry-<session-stamp>.json`, one file per game session). Written atomically (temp file + rename) every interval by the writer thread, never on the render thread. When the primary path is unwritable, LTW falls back to `/sdcard/Documents/LTW/telemetry.json`, then `$LTW_TELEMETRY_FALLBACK_DIR`, `$HOME`, or the current directory.
* `LTW_TELEMETRY_INTERVAL_MS` - Writer interval in milliseconds (250-5000, default 500). Telemetry's own per-frame overhead is measured and reported as `self_overhead_ns_per_frame` in the JSON.
* `LTW_NO_TEXSTATE_CACHE` - Disables the texture state cache (depth-type/internal-format). Rollback switch for the cache introduced for performance. Off by default (cache enabled).
* `LTW_NO_DRAWBUFFERS_CACHE` - Disables skipping redundant `glDrawBuffers` attachment rebinds. Rollback switch for the cache introduced for performance. Off by default (cache enabled).
* `LTW_NO_STREAM_RING` - Disables the persistent stream ring buffers used for indirect-draw parameter uploads and `glMultiDrawElements` index merging, restoring per-call `glBufferData(GL_STREAM_DRAW)`. Rollback switch for the ring introduced for performance. Off by default (ring enabled).
* `LTW_STREAM_RING_MB` - Size of the merged-index stream ring in MB (1-64, default 4). Larger merged index sets fall back to per-call `glBufferData`.

### Linux/macOS/iOS

One needs to patch SDL/GLFW (for now) to force GLES context, resolve all EGL functions through `eglGetProcAddress` and load LTW library instead of the system EGL. This isn't difficult, however, no instructions will be provided for now.

### Android

Use any MC Android launcher using `pojavexec` or MojoLauncher that has LTW built-in.  

Keep note LTW is intended for MojoLauncher usage and may not behave well in other environments. No support will be provided in this case unless really needed.
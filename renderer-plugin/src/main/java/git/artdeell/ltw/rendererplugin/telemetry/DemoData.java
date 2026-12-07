package git.artdeell.ltw.rendererplugin.telemetry;

import java.util.Random;

/**
 * Realistic sample data for the UI demo mode: lets the whole interface be
 * reviewed without a running game. Static seed so screenshots are stable.
 */
public final class DemoData {
    private DemoData() {
    }

    public static String telemetryJson() {
        return "{\"version\":1,\"timestamp_us\":1765100000000000,"
                + "\"avg_fps\":47.8,\"fps_p1\":31.2,\"fps_p01\":24.6,"
                + "\"stability\":78.4,\"bottleneck\":\"cpu-bound\","
                + "\"draw_calls\":918,\"gl_errors\":1}";
    }

    public static float[] frameTimesMs() {
        int n = 600;
        float[] out = new float[n];
        Random rng = new Random(42);
        int nextSpike = 60;
        for (int i = 0; i < n; i++) {
            float base = 20.9f + (rng.nextFloat() - 0.5f) * 6.0f;
            if (i >= nextSpike) {
                base = 38.0f + rng.nextFloat() * 45.0f;
                nextSpike = i + 50 + rng.nextInt(80);
            }
            out[i] = base;
        }
        return out;
    }

    public static String[] logLines() {
        return new String[]{
                "[14:02:11] [INFO] LTW startup: base dir /storage/emulated/0/LTW, config source: file, telemetry: ON",
                "[14:02:11] [INFO] LTW telemetry: target dir /storage/emulated/0/LTW/telemetry writable",
                "[14:02:12] [INFO] GL_RENDERER: Adreno (TM) 619, GL_ES_3.2",
                "[14:02:15] [INFO] compiled 6 shader programs for world shaders in 214 ms",
                "[14:03:02] [WARN] texture upload 2048x2048 took 18 ms (sync on render thread)",
                "[14:03:40] [WARN] merged index set 3.1 MB exceeds ring segment, using glBufferData",
                "[14:04:19] [ERROR] GL_INVALID_OPERATION at glDrawElements (frame 5123)",
                "[14:04:19] [INFO] state after error: VAO bound, program 12, texture unit 0",
                "[14:05:44] [WARN] frame time 68 ms (spike), likely chunk mesh rebuild",
                "[14:06:30] [INFO] draw calls: 918/frame avg, 612 multidraw batches",
                "[14:07:12] [ERROR] shader compile failed for terrain_cutout_mcb: falling back to flat",
                "[14:07:13] [INFO] recovered, no user-visible artifacts reported"
        };
    }

    public static String sampleConfText() {
        return "# LTW config\n"
                + "# Dat telemetry=0 de tat telemetry.\n"
                + "telemetry=1\n";
    }
}

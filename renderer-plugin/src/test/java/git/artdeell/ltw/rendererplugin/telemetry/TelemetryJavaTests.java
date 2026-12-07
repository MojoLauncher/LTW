package git.artdeell.ltw.rendererplugin.telemetry;

import java.io.File;
import java.io.FileWriter;
import java.io.IOException;

public class TelemetryJavaTests {
    private static int failures = 0;

    private static void check(boolean cond, String msg) {
        if (!cond) {
            System.out.println("FAIL: " + msg);
            failures++;
        }
    }

    private static final String REALISTIC = "{\"version\":1,\"timestamp_us\":1733600000000000,"
            + "\"interval_ms\":500,\"frames\":30,\"avg_fps\":58.14,\"fps_p1\":50.00,"
            + "\"fps_p01\":45.50,\"jitter_pct\":16.63,\"spike_pct\":0.10,\"stability\":83.3,"
            + "\"median_us\":16000,\"max_us\":100000,\"bottleneck\":\"cpu-bound\","
            + "\"counters\":{\"draw_calls\":1234,\"shader_compiles\":3,\"shader_compile_us\":50000,"
            + "\"uploads\":10,\"upload_bytes\":45678,\"texcache_hits\":1,\"texcache_misses\":2,"
            + "\"drawbuffers_saved\":3,\"gl_errors\":4,\"ring_waits\":5,\"ring_fallbacks\":6,"
            + "\"gpu_us_total\":0},\"self_overhead_ns_per_frame\":250.0,\"events\":[],"
            + "\"recent_frames\":[16000,16001]}";

    private static void testParserRealistic() {
        TelemetryData d = TelemetryParser.parse(REALISTIC);
        check(d != null, "parser: realistic JSON parses");
        if (d == null) return;
        check(Math.abs(d.avgFps - 58.14) < 0.001, "parser avg_fps");
        check(Math.abs(d.fpsP1 - 50.0) < 0.001, "parser fps_p1");
        check(Math.abs(d.fpsP01 - 45.5) < 0.001, "parser fps_p01");
        check(Math.abs(d.stability - 83.3) < 0.001, "parser stability");
        check("cpu-bound".equals(d.bottleneck), "parser bottleneck");
        check(d.timestampUs == 1733600000000000L, "parser timestamp_us");
        check(d.glErrors == 4, "parser counters.gl_errors");
        check(d.drawCalls == 1234, "parser counters.draw_calls");
    }

    private static void testParserMissingFields() {
        TelemetryData d = TelemetryParser.parse("{\"avg_fps\":60}");
        check(d != null, "parser: partial JSON still parses");
        if (d == null) return;
        check(Math.abs(d.avgFps - 60.0) < 0.001, "parser partial avg_fps");
        check(d.bottleneck == null, "parser partial bottleneck null");
        check(d.fpsP1 < 0, "parser partial fps_p1 marked missing");
    }

    private static void testParserInvalid() {
        check(TelemetryParser.parse("") == null, "parser invalid: empty");
        check(TelemetryParser.parse("not json at all") == null, "parser invalid: garbage");
        check(TelemetryParser.parse("{\"avg_fps\":}") == null, "parser invalid: broken value");
    }

    private static File tempDir() throws IOException {
        File dir = File.createTempFile("ltw_tel_test", "");
        dir.delete();
        dir.mkdirs();
        return dir;
    }

    private static void write(File f, String content) throws IOException {
        FileWriter w = new FileWriter(f);
        w.write(content);
        w.close();
    }

    private static void testReaderPrefersFirstReadable() throws IOException {
        File dir = tempDir();
        File primary = new File(dir, "primary.json");
        File secondary = new File(dir, "secondary.json");
        write(secondary, REALISTIC);
        TelemetryReader.Result r = TelemetryReader.read(
                new String[]{primary.getAbsolutePath(), secondary.getAbsolutePath()});
        check(r.status == TelemetryReader.Status.OK, "reader: falls back to second path");
        check(Math.abs(r.data.avgFps - 58.14) < 0.001, "reader: parsed from fallback");
        check(r.path.equals(secondary.getAbsolutePath()), "reader: reports actual path");
        primary.delete(); secondary.delete(); dir.delete();
    }

    private static void testReaderMissing() throws IOException {
        File dir = tempDir();
        TelemetryReader.Result r = TelemetryReader.read(
                new String[]{new File(dir, "none.json").getAbsolutePath()});
        check(r.status == TelemetryReader.Status.NO_DATA, "reader: missing file -> NO_DATA");
        check(r.data == null, "reader: no data on missing");
        dir.delete();
    }

    private static void testReaderInvalidContent() throws IOException {
        File dir = tempDir();
        File f = new File(dir, "bad.json");
        write(f, "half written garbage");
        TelemetryReader.Result r = TelemetryReader.read(
                new String[]{f.getAbsolutePath()});
        check(r.status == TelemetryReader.Status.INVALID, "reader: garbage -> INVALID");
        f.delete(); dir.delete();
    }

    public static void main(String[] args) throws Exception {
        testParserRealistic();
        testParserMissingFields();
        testParserInvalid();
        testReaderPrefersFirstReadable();
        testReaderMissing();
        testReaderInvalidContent();
        if (failures > 0) {
            System.out.println(failures + " telemetry java test(s) failed");
            System.exit(1);
        }
        System.out.println("all telemetry java tests passed");
    }
}

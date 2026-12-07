package git.artdeell.ltw.rendererplugin.telemetry;

public class DemoDataJavaTests {
    private static int failures = 0;

    private static void check(boolean cond, String msg) {
        if (!cond) {
            System.out.println("FAIL: " + msg);
            failures++;
        }
    }

    private static void testTelemetryJsonParses() {
        String json = DemoData.telemetryJson();
        check(json != null && json.length() > 0, "demo: json present");
        TelemetryData d = TelemetryParser.parse(json);
        check(d != null, "demo: json parsed by TelemetryParser");
        if (d != null) {
            check(d.avgFps > 15.0 && d.avgFps < 240.0, "demo: avgFps plausible");
            check(d.stability >= 0.0 && d.stability <= 100.0, "demo: stability in range");
            check(d.bottleneck != null && d.bottleneck.length() > 0, "demo: bottleneck present");
            check(d.drawCalls > 0, "demo: draw calls present");
        }
    }

    private static void testFrameTimesRealistic() {
        float[] ft = DemoData.frameTimesMs();
        check(ft != null && ft.length >= 300, "demo: frame times long enough");
        float[] sorted = ft.clone();
        java.util.Arrays.sort(sorted);
        float median = sorted[sorted.length / 2];
        boolean hasSpike = false;
        for (float v : ft) {
            if (v > median * 2.0f && v > 33.0f) {
                hasSpike = true;
                break;
            }
        }
        check(hasSpike, "demo: has visible spikes");
        check(median > 5.0f && median < 50.0f, "demo: median frametime plausible");
    }

    private static void testLogLinesMixedLevels() {
        String[] lines = DemoData.logLines();
        check(lines != null && lines.length >= 5, "demo: log lines present");
        boolean hasWarn = false;
        boolean hasError = false;
        for (String line : lines) {
            check(line != null && line.length() > 0, "demo: no empty log line");
            if (line.contains("[WARN]")) hasWarn = true;
            if (line.contains("[ERROR]")) hasError = true;
        }
        check(hasWarn, "demo: has WARN lines");
        check(hasError, "demo: has ERROR lines");
    }

    public static void main(String[] args) {
        testTelemetryJsonParses();
        testFrameTimesRealistic();
        testLogLinesMixedLevels();
        if (failures > 0) {
            System.out.println(failures + " demo data test(s) failed");
            System.exit(1);
        }
        System.out.println("all demo data tests passed");
    }
}

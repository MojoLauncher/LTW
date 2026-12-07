package git.artdeell.ltw.rendererplugin.telemetry;

import java.io.File;
import java.io.FileWriter;
import java.io.IOException;

public class ReaderNewestJavaTests {
    private static int failures = 0;

    private static void check(boolean cond, String msg) {
        if (!cond) {
            System.out.println("FAIL: " + msg);
            failures++;
        }
    }

    private static final String JSON_A =
            "{\"version\":1,\"timestamp_us\":1000,\"avg_fps\":60.0,\"fps_p1\":55.0,"
            + "\"fps_p01\":50.0,\"stability\":90.0,\"bottleneck\":\"cpu-bound\","
            + "\"counters\":{\"draw_calls\":1,\"gl_errors\":0}}";
    private static final String JSON_B =
            "{\"version\":1,\"timestamp_us\":2000,\"avg_fps\":40.0,\"fps_p1\":35.0,"
            + "\"fps_p01\":30.0,\"stability\":70.0,\"bottleneck\":\"memory-bound\","
            + "\"counters\":{\"draw_calls\":2,\"gl_errors\":0}}";

    private static void write(File f, String content) throws IOException {
        FileWriter w = new FileWriter(f);
        w.write(content);
        w.close();
    }

    private static void testReadNewestPicksLatestModified() throws IOException, InterruptedException {
        File dir = new File("/tmp/ltw_newest_test-" + System.nanoTime());
        dir.mkdirs();
        File a = new File(dir, "telemetry-20261207-100000.json");
        File b = new File(dir, "telemetry-20261207-120000.json");
        write(a, JSON_A);
        Thread.sleep(30);
        write(b, JSON_B);
        TelemetryReader.Result r = TelemetryReader.readNewest(dir);
        check(r.status == TelemetryReader.Status.OK, "newest: parses newest file");
        check(r.data != null && Math.abs(r.data.avgFps - 40.0) < 0.001,
              "newest: values come from the newest file");
        check(r.path.endsWith("telemetry-20261207-120000.json"), "newest: newest path chosen");
        deleteRecursively(dir);
    }

    private static void testReadNewestMissingDir() throws IOException {
        File dir = new File("/tmp/ltw_newest_missing-" + System.nanoTime());
        TelemetryReader.Result r = TelemetryReader.readNewest(dir);
        check(r.status == TelemetryReader.Status.NO_DATA, "newest: missing dir -> NO_DATA");
    }

    private static void testProbeWrite() throws IOException {
        File base = new File("/tmp/ltw_probe_test-" + System.nanoTime());
        base.mkdirs();
        StringBuilder reason = new StringBuilder();
        check(StorageSetup.probeWrite(base, reason), "probe: writable dir passes");
        check(reason.length() == 0, "probe: no reason on success");
        check(!new File(base, ".ltw-probe").exists(), "probe: probe file cleaned up");
        File readOnly = new File("/tmp/ltw_probe_ro-" + System.nanoTime());
        readOnly.mkdirs();
        readOnly.setWritable(false);
        StringBuilder reason2 = new StringBuilder();
        boolean ok = StorageSetup.probeWrite(readOnly, reason2);
        check(!ok, "probe: read-only dir fails");
        check(reason2.length() > 0, "probe: reason reported for read-only");
        readOnly.setWritable(true);
        deleteRecursively(base);
        deleteRecursively(readOnly);
    }

    private static void deleteRecursively(File f) {
        File[] children = f.listFiles();
        if (children != null) for (File c : children) deleteRecursively(c);
        f.delete();
    }

    public static void main(String[] args) throws Exception {
        testReadNewestPicksLatestModified();
        testReadNewestMissingDir();
        testProbeWrite();
        if (failures > 0) {
            System.out.println(failures + " newest/probe java test(s) failed");
            System.exit(1);
        }
        System.out.println("all newest/probe java tests passed");
    }
}

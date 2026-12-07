package git.artdeell.ltw.rendererplugin.telemetry;

import java.io.File;
import java.io.IOException;

public class StorageSetupJavaTests {
    private static int failures = 0;

    private static void check(boolean cond, String msg) {
        if (!cond) {
            System.out.println("FAIL: " + msg);
            failures++;
        }
    }

    private static void testEnsureDirs() throws IOException {
        File base = new File("/tmp/ltw_storage_test-" + System.nanoTime());
        File created = StorageSetup.ensureLtwDirs(base);
        check(new File(base, "telemetry").isDirectory(), "storage: telemetry dir created");
        check(new File(base, "logs").isDirectory(), "storage: logs dir created");
        check(created.equals(base), "storage: returns base dir");
        StorageSetup.ensureLtwDirs(base);
        check(new File(base, "telemetry").isDirectory(), "storage: idempotent");
        deleteRecursively(base);
    }

    private static void deleteRecursively(File f) {
        File[] children = f.listFiles();
        if (children != null) for (File c : children) deleteRecursively(c);
        f.delete();
    }

    public static void main(String[] args) throws Exception {
        testEnsureDirs();
        if (failures > 0) {
            System.out.println(failures + " storage setup test(s) failed");
            System.exit(1);
        }
        System.out.println("all storage setup java tests passed");
    }
}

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

    private static void testEnsureDirsReportsReason() throws IOException {
        StringBuilder reason = new StringBuilder();
        File base = new File("/tmp/ltw_storage_reason-" + System.nanoTime());
        boolean ok = StorageSetup.ensureLtwDirs(base, reason);
        check(ok, "storage2: creates tree under missing parent");
        check(reason.length() == 0, "storage2: no reason on success");
        check(new File(base, "telemetry").isDirectory(), "storage2: telemetry dir created");
        check(new File(base, "logs").isDirectory(), "storage2: logs dir created");
        File parent = new File("/tmp/ltw_storage_ro-" + System.nanoTime());
        parent.mkdirs();
        parent.setWritable(false);
        StringBuilder reason2 = new StringBuilder();
        boolean ok2 = StorageSetup.ensureLtwDirs(new File(parent, "LTW"), reason2);
        check(!ok2, "storage2: fails on read-only parent");
        check(reason2.length() > 0, "storage2: reason reported on failure");
        parent.setWritable(true);
        deleteRecursively(base);
        deleteRecursively(parent);
    }

    public static void main(String[] args) throws Exception {
        testEnsureDirs();
        testEnsureDirsReportsReason();
        if (failures > 0) {
            System.out.println(failures + " storage setup test(s) failed");
            System.exit(1);
        }
        System.out.println("all storage setup java tests passed");
    }
}

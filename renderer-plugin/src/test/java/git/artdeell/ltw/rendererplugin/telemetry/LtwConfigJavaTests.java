package git.artdeell.ltw.rendererplugin.telemetry;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileWriter;
import java.io.IOException;

public class LtwConfigJavaTests {
    private static int failures = 0;

    private static void check(boolean cond, String msg) {
        if (!cond) {
            System.out.println("FAIL: " + msg);
            failures++;
        }
    }

    private static String readAll(File f) throws IOException {
        FileInputStream in = new FileInputStream(f);
        try {
            byte[] buf = new byte[(int) f.length()];
            int off = 0;
            while (off < buf.length) {
                int n = in.read(buf, off, buf.length - off);
                if (n < 0) break;
                off += n;
            }
            return new String(buf, 0, off, "UTF-8");
        } finally {
            in.close();
        }
    }

    private static void testCreatesDefaultWhenMissing() throws IOException {
        File base = new File("/tmp/ltw_conf_java-" + System.nanoTime());
        StorageSetup.ensureLtwDirs(base);
        StringBuilder reason = new StringBuilder();
        boolean ok = LtwConfig.ensureDefaultConf(base, reason);
        check(ok, "conf-app: creates default when missing");
        check(reason.length() == 0, "conf-app: no reason on success");
        File conf = new File(base, "ltw.conf");
        check(conf.isFile(), "conf-app: ltw.conf exists");
        check(readAll(conf).contains("telemetry=1"), "conf-app: default enables telemetry");
        deleteRecursively(base);
    }

    private static void testNeverOverwritesExisting() throws IOException {
        File base = new File("/tmp/ltw_conf_java_keep-" + System.nanoTime());
        base.mkdirs();
        File conf = new File(base, "ltw.conf");
        String custom = "telemetry=0\nmy_custom_key=hello world\n";
        FileWriter w = new FileWriter(conf);
        w.write(custom);
        w.close();
        StringBuilder reason = new StringBuilder();
        check(LtwConfig.ensureDefaultConf(base, reason), "conf-app: existing file returns true");
        check(custom.equals(readAll(conf)), "conf-app: existing content preserved byte-identical");
        deleteRecursively(base);
    }

    private static void testEmptyFilePreserved() throws IOException {
        File base = new File("/tmp/ltw_conf_java_empty-" + System.nanoTime());
        base.mkdirs();
        File conf = new File(base, "ltw.conf");
        new FileWriter(conf).close();
        StringBuilder reason = new StringBuilder();
        check(LtwConfig.ensureDefaultConf(base, reason), "conf-app: empty file returns true");
        check(conf.length() == 0L, "conf-app: empty file left empty, not overwritten");
        deleteRecursively(base);
    }

    private static void testReadOnlyDirFailsWithReason() throws IOException {
        File parent = new File("/tmp/ltw_conf_java_ro-" + System.nanoTime());
        parent.mkdirs();
        parent.setWritable(false);
        StringBuilder reason = new StringBuilder();
        boolean ok = LtwConfig.ensureDefaultConf(parent, reason);
        check(!ok, "conf-app: read-only dir fails");
        check(reason.length() > 0, "conf-app: reason reported for read-only dir");
        parent.setWritable(true);
        deleteRecursively(parent);
    }

    private static void deleteRecursively(File f) {
        File[] children = f.listFiles();
        if (children != null) for (File c : children) deleteRecursively(c);
        f.delete();
    }

    public static void main(String[] args) throws Exception {
        testCreatesDefaultWhenMissing();
        testNeverOverwritesExisting();
        testEmptyFilePreserved();
        testReadOnlyDirFailsWithReason();
        if (failures > 0) {
            System.out.println(failures + " ltw.conf java test(s) failed");
            System.exit(1);
        }
        System.out.println("all ltw.conf java tests passed");
    }
}

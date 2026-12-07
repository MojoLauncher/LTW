package git.artdeell.ltw.rendererplugin.telemetry;

import java.io.File;
import java.io.FileWriter;
import java.io.IOException;

/** Creates the fixed LTW directory layout. Pure Java. */
public final class StorageSetup {
    public static final String DEFAULT_BASE = "/storage/emulated/0/LTW";

    private StorageSetup() {
    }

    public static File ensureLtwDirs(File base) {
        ensureLtwDirs(base, new StringBuilder());
        return base;
    }

    /**
     * Creates base/, base/telemetry/, base/logs/ if missing.
     * Returns true when all three exist afterwards; on failure appends a
     * human-readable reason (path + cause) to the builder.
     */
    public static boolean ensureLtwDirs(File base, StringBuilder reason) {
        boolean ok = true;
        ok &= ensureDir(base, reason);
        ok &= ensureDir(new File(base, "telemetry"), reason);
        ok &= ensureDir(new File(base, "logs"), reason);
        return ok;
    }

    private static boolean ensureDir(File dir, StringBuilder reason) {
        if (dir.isDirectory()) return true;
        if (!dir.mkdirs() && !dir.isDirectory()) {
            reason.append("kh\u00f4ng t\u1ea1o \u0111\u01b0\u1ee3c th\u01b0 m\u1ee5c ").append(dir.getPath());
            File parent = dir.getParentFile();
            if (parent != null && !parent.canWrite()) {
                reason.append(" (th\u01b0 m\u1ee5c cha kh\u00f4ng ghi \u0111\u01b0\u1ee3c \u2014 thi\u1ebfu quy\u1ec1n?)");
            }
            reason.append('\n');
            return false;
        }
        return true;
    }

    /**
     * Tries to write and remove a probe file inside dir.
     * Returns true on success; on failure appends a reason to the builder.
     */
    public static boolean probeWrite(File dir, StringBuilder reason) {
        File probe = new File(dir, ".ltw-probe");
        try {
            FileWriter w = new FileWriter(probe);
            w.write("ok");
            w.close();
            probe.delete();
            return true;
        } catch (IOException e) {
            reason.append(e.toString());
            return false;
        }
    }
}

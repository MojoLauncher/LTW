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
        base.mkdirs();
        new File(base, "telemetry").mkdirs();
        new File(base, "logs").mkdirs();
        return base;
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

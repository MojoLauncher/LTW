package git.artdeell.ltw.rendererplugin.telemetry;

import java.io.File;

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
}

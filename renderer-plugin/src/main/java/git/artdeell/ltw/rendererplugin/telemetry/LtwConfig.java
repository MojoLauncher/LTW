package git.artdeell.ltw.rendererplugin.telemetry;

import java.io.File;
import java.io.FileWriter;
import java.io.IOException;

/** Creates the default ltw.conf. Never overwrites or deletes an existing file. */
public final class LtwConfig {
    public static final String DEFAULT_CONF =
            "# LTW config\n"
            + "# Dat telemetry=0 de tat telemetry.\n"
            + "telemetry=1\n";

    private LtwConfig() {
    }

    /**
     * Creates base/ltw.conf with default content only when the file does not
     * exist yet. An existing file (even empty or user-edited) is never touched.
     * Returns true when the file exists afterwards; on failure appends a
     * reason to the builder.
     */
    public static boolean ensureDefaultConf(File base, StringBuilder reason) {
        File conf = new File(base, "ltw.conf");
        if (conf.exists()) return true;
        try {
            FileWriter w = new FileWriter(conf);
            w.write(DEFAULT_CONF);
            w.close();
            return true;
        } catch (IOException e) {
            reason.append(conf.getPath()).append(": ").append(e.toString());
            return false;
        }
    }
}

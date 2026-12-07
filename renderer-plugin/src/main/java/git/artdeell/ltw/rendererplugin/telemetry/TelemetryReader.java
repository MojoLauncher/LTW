package git.artdeell.ltw.rendererplugin.telemetry;

import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;

/** Reads telemetry.json from the first readable candidate path. Pure Java. */
public final class TelemetryReader {
    public enum Status { OK, NO_DATA, INVALID }

    public static class Result {
        public final Status status;
        public final TelemetryData data;
        public final String path;

        Result(Status status, TelemetryData data, String path) {
            this.status = status;
            this.data = data;
            this.path = path;
        }
    }

    private TelemetryReader() {
    }

    public static Result read(String[] candidatePaths) {
        for (String path : candidatePaths) {
            File file = new File(path);
            if (!file.isFile() || !file.canRead()) continue;
            try {
                TelemetryData data = TelemetryParser.parse(readAll(file));
                if (data != null) {
                    return new Result(Status.OK, data, path);
                }
                return new Result(Status.INVALID, null, path);
            } catch (IOException ignored) {
            }
        }
        return new Result(Status.NO_DATA, null, null);
    }

    public static Result readNewest(File telemetryDir) {
        File newest = null;
        File[] files = telemetryDir.listFiles();
        if (files != null) {
            for (File f : files) {
                if (!f.isFile() || !f.canRead()) continue;
                if (!f.getName().startsWith("telemetry-")) continue;
                if (!f.getName().endsWith(".json")) continue;
                if (newest == null || f.lastModified() > newest.lastModified()) newest = f;
            }
        }
        if (newest == null) return new Result(Status.NO_DATA, null, null);
        try {
            TelemetryData data = TelemetryParser.parse(readAll(newest));
            if (data != null) return new Result(Status.OK, data, newest.getAbsolutePath());
            return new Result(Status.INVALID, null, newest.getAbsolutePath());
        } catch (IOException e) {
            return new Result(Status.INVALID, null, newest.getAbsolutePath());
        }
    }

    private static String readAll(File file) throws IOException {
        FileInputStream in = new FileInputStream(file);
        try {
            byte[] buffer = new byte[(int) Math.min(file.length(), 262144L)];
            int read = 0;
            while (read < buffer.length) {
                int n = in.read(buffer, read, buffer.length - read);
                if (n < 0) break;
                read += n;
            }
            return new String(buffer, 0, read, StandardCharsets.UTF_8);
        } finally {
            in.close();
        }
    }
}

package git.artdeell.ltw.rendererplugin.telemetry;

/**
 * Flat-JSON field extractor for LTW telemetry.json (machine-generated schema,
 * keys are unique). Pure Java so it can be unit-tested on the host JVM.
 */
public final class TelemetryParser {
    private TelemetryParser() {
    }

    public static TelemetryData parse(String json) {
        if (json == null || json.isEmpty()) return null;
        if (json.indexOf('{') < 0) return null;
        long timestampUs = getLong(json, "timestamp_us", -1L);
        double avgFps = getDouble(json, "avg_fps", Double.NaN);
        double fpsP1 = getDouble(json, "fps_p1", -1.0);
        double fpsP01 = getDouble(json, "fps_p01", -1.0);
        double stability = getDouble(json, "stability", -1.0);
        String bottleneck = getString(json, "bottleneck");
        long glErrors = getLong(json, "gl_errors", 0L);
        long drawCalls = getLong(json, "draw_calls", 0L);
        if (Double.isNaN(avgFps) && bottleneck == null) return null;
        return new TelemetryData(timestampUs, avgFps, fpsP1, fpsP01, stability,
                bottleneck, glErrors, drawCalls);
    }

    static int findValueStart(String json, String key) {
        String needle = "\"" + key + "\":";
        int idx = json.indexOf(needle);
        if (idx < 0) return -1;
        int start = idx + needle.length();
        while (start < json.length() && (json.charAt(start) == ' ')) start++;
        return start;
    }

    static double getDouble(String json, String key, double fallback) {
        int start = findValueStart(json, key);
        if (start < 0) return fallback;
        int end = start;
        while (end < json.length()) {
            char c = json.charAt(end);
            if ((c >= '0' && c <= '9') || c == '-' || c == '+' || c == '.' || c == 'e' || c == 'E') {
                end++;
            } else {
                break;
            }
        }
        if (end == start) return fallback;
        try {
            return Double.parseDouble(json.substring(start, end));
        } catch (NumberFormatException e) {
            return fallback;
        }
    }

    static long getLong(String json, String key, long fallback) {
        int start = findValueStart(json, key);
        if (start < 0) return fallback;
        int end = start;
        while (end < json.length()) {
            char c = json.charAt(end);
            if ((c >= '0' && c <= '9') || c == '-') end++;
            else break;
        }
        if (end == start) return fallback;
        try {
            return Long.parseLong(json.substring(start, end));
        } catch (NumberFormatException e) {
            return fallback;
        }
    }

    static String getString(String json, String key) {
        int start = findValueStart(json, key);
        if (start < 0 || start >= json.length() || json.charAt(start) != '"') return null;
        StringBuilder sb = new StringBuilder();
        for (int i = start + 1; i < json.length(); i++) {
            char c = json.charAt(i);
            if (c == '\\') {
                if (i + 1 < json.length()) sb.append(json.charAt(++i));
            } else if (c == '"') {
                return sb.toString();
            } else {
                sb.append(c);
            }
        }
        return null;
    }
}

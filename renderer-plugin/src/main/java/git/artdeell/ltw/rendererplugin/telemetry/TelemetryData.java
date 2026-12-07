package git.artdeell.ltw.rendererplugin.telemetry;

public class TelemetryData {
    public final long timestampUs;
    public final double avgFps;
    public final double fpsP1;
    public final double fpsP01;
    public final double stability;
    public final String bottleneck;
    public final long glErrors;
    public final long drawCalls;

    public TelemetryData(long timestampUs, double avgFps, double fpsP1, double fpsP01,
                         double stability, String bottleneck, long glErrors, long drawCalls) {
        this.timestampUs = timestampUs;
        this.avgFps = avgFps;
        this.fpsP1 = fpsP1;
        this.fpsP01 = fpsP01;
        this.stability = stability;
        this.bottleneck = bottleneck;
        this.glErrors = glErrors;
        this.drawCalls = drawCalls;
    }
}

package git.artdeell.ltw.rendererplugin.ui;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.view.View;

/**
 * Base Canvas line chart for frame times. Redraws only when data changes
 * (setData triggers one invalidate). No allocation inside onDraw.
 */
public class ChartView extends View {
    private static final float SPIKE_THRESHOLD_MS = 33.3f;

    private final Paint gridPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint linePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint spikePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Path path = new Path();
    private float[] values;

    public ChartView(Context c) {
        super(c);
        gridPaint.setColor(0x22FFFFFF);
        gridPaint.setStrokeWidth(Ui.dp(c, 1));
        linePaint.setColor(Ui.ACCENT);
        linePaint.setStyle(Paint.Style.STROKE);
        linePaint.setStrokeWidth(Ui.dp(c, 2));
        linePaint.setStrokeJoin(Paint.Join.ROUND);
        linePaint.setStrokeCap(Paint.Cap.ROUND);
        spikePaint.setColor(Ui.BAD);
        spikePaint.setStyle(Paint.Style.FILL);
        setMinimumHeight(Ui.dp(c, 160));
        setBackground(Ui.surface(c, Ui.SURFACE));
    }

    public void setData(float[] frameTimesMs) {
        values = frameTimesMs;
        invalidate();
    }

    @Override
    protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        if (values == null || values.length < 2) return;
        int w = getWidth();
        int h = getHeight();
        float pad = Ui.dp(getContext(), Ui.SPACE_MD);
        float chartH = h - 2 * pad;
        float max = 1.0f;
        for (float v : values) {
            if (v > max) max = v;
        }
        max *= 1.1f;
        for (int i = 1; i <= 3; i++) {
            float y = pad + chartH * i / 4f;
            canvas.drawLine(0, y, w, y, gridPaint);
        }
        float stepX = (w - 2 * pad) / (values.length - 1);
        path.reset();
        for (int i = 0; i < values.length; i++) {
            float x = pad + stepX * i;
            float y = pad + chartH * (1f - Math.min(values[i] / max, 1f));
            if (i == 0) path.moveTo(x, y);
            else path.lineTo(x, y);
        }
        canvas.drawPath(path, linePaint);
        float dotR = Ui.dp(getContext(), 3);
        for (int i = 0; i < values.length; i++) {
            if (values[i] > SPIKE_THRESHOLD_MS) {
                float x = pad + stepX * i;
                float y = pad + chartH * (1f - Math.min(values[i] / max, 1f));
                canvas.drawCircle(x, y, dotR, spikePaint);
            }
        }
    }
}

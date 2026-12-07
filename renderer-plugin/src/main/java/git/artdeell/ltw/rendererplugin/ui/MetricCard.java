package git.artdeell.ltw.rendererplugin.ui;

import android.content.Context;
import android.graphics.Typeface;
import android.util.TypedValue;
import android.widget.LinearLayout;
import android.widget.TextView;

/** Large number + label + optional caption, used for FPS / stability metrics. */
public class MetricCard extends LinearLayout {
    private final TextView valueView;
    private final TextView captionView;

    public MetricCard(Context c, String label) {
        super(c);
        setOrientation(VERTICAL);
        setBackground(Ui.surface(c, Ui.SURFACE));
        int pad = Ui.dp(c, Ui.SPACE_MD);
        setPadding(pad, pad, pad, pad);

        valueView = new TextView(c);
        valueView.setTextColor(Ui.TEXT_PRIMARY);
        valueView.setTextSize(TypedValue.COMPLEX_UNIT_SP, Ui.TYPE_METRIC);
        valueView.setTypeface(Typeface.DEFAULT_BOLD);
        addView(valueView);

        TextView labelView = new TextView(c);
        labelView.setText(label);
        labelView.setTextColor(Ui.TEXT_SECONDARY);
        labelView.setTextSize(TypedValue.COMPLEX_UNIT_SP, Ui.TYPE_LABEL);
        addView(labelView);

        captionView = new TextView(c);
        captionView.setTextColor(Ui.TEXT_SECONDARY);
        captionView.setTextSize(TypedValue.COMPLEX_UNIT_SP, Ui.TYPE_CAPTION);
        captionView.setVisibility(GONE);
        addView(captionView);
    }

    public void setValue(String text) {
        valueView.setText(text);
    }

    public void setValueColor(int color) {
        valueView.setTextColor(color);
    }

    public void setCaption(String text) {
        if (text == null) {
            captionView.setVisibility(GONE);
        } else {
            captionView.setText(text);
            captionView.setVisibility(VISIBLE);
        }
    }
}

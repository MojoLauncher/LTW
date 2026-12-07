package git.artdeell.ltw.rendererplugin.ui;

import android.content.Context;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.util.TypedValue;
import android.view.Gravity;
import android.widget.TextView;

/** Reusable styled widgets: section header, status banner, chip. */
public final class Widgets {
    private Widgets() {
    }

    public static TextView sectionHeader(Context c, CharSequence text) {
        TextView v = new TextView(c);
        v.setText(text);
        v.setTextColor(Ui.TEXT_SECONDARY);
        v.setTextSize(TypedValue.COMPLEX_UNIT_SP, Ui.TYPE_LABEL);
        v.setTypeface(Typeface.DEFAULT_BOLD);
        v.setAllCaps(true);
        v.setPadding(0, Ui.dp(c, Ui.SPACE_LG), 0, Ui.dp(c, Ui.SPACE_SM));
        return v;
    }

    public static TextView statusBanner(Context c, CharSequence text, int color) {
        TextView v = new TextView(c);
        v.setText(text);
        v.setTextColor(color);
        v.setTextSize(TypedValue.COMPLEX_UNIT_SP, Ui.TYPE_BODY);
        v.setLineSpacing(Ui.dp(c, Ui.SPACE_XS), 1.0f);
        int pad = Ui.dp(c, Ui.SPACE_MD);
        v.setBackground(Ui.surface(c, Ui.SURFACE_HIGH));
        v.setPadding(pad, pad, pad, pad);
        return v;
    }

    public static TextView chip(Context c, CharSequence text, int color) {
        TextView v = new TextView(c);
        v.setText(text);
        v.setTextColor(color);
        v.setTextSize(TypedValue.COMPLEX_UNIT_SP, Ui.TYPE_LABEL);
        v.setTypeface(Typeface.DEFAULT_BOLD);
        GradientDrawable bg = Ui.surface(c, Ui.SURFACE_HIGH);
        bg.setCornerRadius(Ui.dp(c, 20));
        v.setBackground(bg);
        int hpad = Ui.dp(c, Ui.SPACE_MD);
        int vpad = Ui.dp(c, Ui.SPACE_SM);
        v.setPadding(hpad, vpad, hpad, vpad);
        v.setMinHeight(Ui.dp(c, 32));
        v.setGravity(Gravity.CENTER);
        return v;
    }
}

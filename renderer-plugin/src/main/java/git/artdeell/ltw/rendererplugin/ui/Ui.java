package git.artdeell.ltw.rendererplugin.ui;

import android.content.Context;
import android.graphics.drawable.GradientDrawable;

/**
 * Design tokens: single source of truth for colors, type scale, spacing,
 * radii and touch targets. Dark-mode only.
 */
public final class Ui {
    public static final int BG = 0xFF0F1012;
    public static final int SURFACE = 0xFF1A1C1F;
    public static final int SURFACE_HIGH = 0xFF25282C;
    public static final int TEXT_PRIMARY = 0xFFE8EAED;
    public static final int TEXT_SECONDARY = 0xFF9AA0A6;
    public static final int ACCENT = 0xFF8AB4F8;
    public static final int GOOD = 0xFF81C995;
    public static final int WARN = 0xFFFDD663;
    public static final int BAD = 0xFFF28B82;

    public static final int TYPE_TITLE = 22;
    public static final int TYPE_METRIC = 30;
    public static final int TYPE_BODY = 15;
    public static final int TYPE_LABEL = 13;
    public static final int TYPE_CAPTION = 12;

    public static final int SPACE_XS = 4;
    public static final int SPACE_SM = 8;
    public static final int SPACE_MD = 12;
    public static final int SPACE_LG = 16;
    public static final int SPACE_XL = 20;
    public static final int RADIUS_DP = 12;
    public static final int TOUCH_MIN_DP = 48;

    private Ui() {
    }

    public static int dp(Context c, int v) {
        return (int) (v * c.getResources().getDisplayMetrics().density + 0.5f);
    }

    public static float sp(Context c, int v) {
        return v * c.getResources().getDisplayMetrics().scaledDensity;
    }

    public static GradientDrawable surface(Context c, int color) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(color);
        d.setCornerRadius(dp(c, RADIUS_DP));
        return d;
    }
}

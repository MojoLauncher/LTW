package git.artdeell.ltw.rendererplugin;

import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.graphics.Typeface;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.os.Handler;
import android.os.Looper;
import android.provider.Settings;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;

import git.artdeell.ltw.rendererplugin.telemetry.DemoData;
import git.artdeell.ltw.rendererplugin.telemetry.LtwConfig;
import git.artdeell.ltw.rendererplugin.telemetry.StorageSetup;
import git.artdeell.ltw.rendererplugin.telemetry.TelemetryData;
import git.artdeell.ltw.rendererplugin.telemetry.TelemetryParser;
import git.artdeell.ltw.rendererplugin.telemetry.TelemetryReader;
import git.artdeell.ltw.rendererplugin.ui.ChartView;
import git.artdeell.ltw.rendererplugin.ui.MetricCard;
import git.artdeell.ltw.rendererplugin.ui.Ui;
import git.artdeell.ltw.rendererplugin.ui.Widgets;

public class MainActivity extends Activity {

    private static final long REFRESH_INTERVAL_MS = 1000L;
    private static final int REQUEST_LEGACY_STORAGE = 1;
    private static final String PRIMARY_PATH = "/sdcard/Documents/LTW/telemetry.json";
    private static final String ALT_PATH = "/sdcard/LTW/telemetry.json";
    private static final int LOG_TAIL_BYTES = 65536;

    private static final int SCREEN_OVERVIEW = 0;
    private static final int SCREEN_CHART = 1;
    private static final int SCREEN_BOTTLENECK = 2;
    private static final int SCREEN_CONFIG = 3;
    private static final int SCREEN_LOG = 4;
    private static final int SCREEN_COUNT = 5;

    private static final int LOG_FILTER_ALL = 0;
    private static final int LOG_FILTER_WARN = 1;
    private static final int LOG_FILTER_ERROR = 2;

    private final Handler handler = new Handler(Looper.getMainLooper());
    private final Runnable refreshTask = new Runnable() {
        @Override
        public void run() {
            refresh();
        }
    };

    private FrameLayout contentFrame;
    private final View[] screens = new View[SCREEN_COUNT];
    private TextView[] navItems;
    private int currentScreen = SCREEN_OVERVIEW;
    private boolean demoMode;
    private Button demoButton;

    private TextView overviewBanner;
    private LinearLayout overviewCards;
    private MetricCard fpsCard;
    private MetricCard p1Card;
    private MetricCard p01Card;
    private MetricCard stabilityCard;
    private TextView bottleneckChip;
    private TextView sourceCaption;

    private TextView chartBanner;
    private ChartView chartView;
    private TextView chartCaption;

    private TextView bottleneckBanner;
    private LinearLayout[] bottleneckRows;

    private TextView configBanner;
    private TextView configBody;

    private TextView logBanner;
    private TextView logBody;
    private TextView[] logFilterChips;
    private int logFilter = LOG_FILTER_ALL;
    private String[] lastLogLines;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(buildContentView());
        refresh();
    }

    @Override
    protected void onResume() {
        super.onResume();
        handler.removeCallbacks(refreshTask);
        refresh();
    }

    @Override
    protected void onPause() {
        super.onPause();
        handler.removeCallbacks(refreshTask);
    }

    private ViewGroup buildContentView() {
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(Ui.BG);

        LinearLayout header = new LinearLayout(this);
        header.setOrientation(LinearLayout.HORIZONTAL);
        header.setGravity(Gravity.CENTER_VERTICAL);
        int pad = Ui.dp(this, Ui.SPACE_XL);
        int padSm = Ui.dp(this, Ui.SPACE_SM);
        header.setPadding(pad, padSm, pad, padSm);
        root.addView(header, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        TextView title = new TextView(this);
        title.setText(R.string.perf_title);
        title.setTextColor(Ui.TEXT_PRIMARY);
        title.setTextSize(TypedValue.COMPLEX_UNIT_SP, Ui.TYPE_TITLE);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        LinearLayout.LayoutParams tp = new LinearLayout.LayoutParams(0,
                ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        header.addView(title, tp);

        demoButton = new Button(this);
        demoButton.setText(R.string.perf_demo_off);
        demoButton.setAllCaps(false);
        demoButton.setMinHeight(Ui.dp(this, Ui.TOUCH_MIN_DP));
        demoButton.setMinimumHeight(Ui.dp(this, Ui.TOUCH_MIN_DP));
        demoButton.setOnClickListener(v -> toggleDemoMode());
        header.addView(demoButton, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        contentFrame = new FrameLayout(this);
        root.addView(contentFrame, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));

        View divider = new View(this);
        divider.setBackgroundColor(0x33FFFFFF);
        root.addView(divider, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, Ui.dp(this, 1)));

        root.addView(buildBottomNav(), new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, Ui.dp(this, 58)));

        screens[SCREEN_OVERVIEW] = buildOverviewScreen();
        screens[SCREEN_CHART] = buildChartScreen();
        screens[SCREEN_BOTTLENECK] = buildBottleneckScreen();
        screens[SCREEN_CONFIG] = buildConfigScreen();
        screens[SCREEN_LOG] = buildLogScreen();
        for (View s : screens) s.setVisibility(View.GONE);
        contentFrame.addView(screens[SCREEN_OVERVIEW]);
        showScreen(SCREEN_OVERVIEW);
        return root;
    }

    private View buildBottomNav() {
        LinearLayout nav = new LinearLayout(this);
        nav.setOrientation(LinearLayout.HORIZONTAL);
        nav.setBackgroundColor(Ui.SURFACE);
        String[] labels = {
                getString(R.string.nav_overview),
                getString(R.string.nav_chart),
                getString(R.string.nav_bottleneck),
                getString(R.string.nav_config),
                getString(R.string.nav_log)
        };
        navItems = new TextView[SCREEN_COUNT];
        for (int i = 0; i < SCREEN_COUNT; i++) {
            TextView item = new TextView(this);
            item.setText(labels[i]);
            item.setContentDescription(labels[i]);
            item.setGravity(Gravity.CENTER);
            item.setTextSize(TypedValue.COMPLEX_UNIT_SP, Ui.TYPE_LABEL);
            item.setClickable(true);
            item.setFocusable(true);
            final int index = i;
            item.setOnClickListener(v -> showScreen(index));
            nav.addView(item, new LinearLayout.LayoutParams(0,
                    ViewGroup.LayoutParams.MATCH_PARENT, 1f));
            navItems[i] = item;
        }
        styleNav();
        return nav;
    }

    private void styleNav() {
        for (int i = 0; i < SCREEN_COUNT; i++) {
            TextView item = navItems[i];
            if (i == currentScreen) {
                item.setTextColor(Ui.ACCENT);
                item.setTypeface(Typeface.DEFAULT_BOLD);
            } else {
                item.setTextColor(Ui.TEXT_SECONDARY);
                item.setTypeface(Typeface.DEFAULT);
            }
        }
    }

    private void showScreen(int index) {
        if (index == currentScreen && screens[index].getVisibility() == View.VISIBLE) return;
        screens[currentScreen].setVisibility(View.GONE);
        currentScreen = index;
        screens[currentScreen].setVisibility(View.VISIBLE);
        styleNav();
        refresh();
    }

    private ScrollView buildOverviewScreen() {
        ScrollView scroll = baseScroll();
        LinearLayout root = verticalRoot(scroll);

        overviewBanner = Widgets.statusBanner(this, "", Ui.WARN);
        root.addView(overviewBanner);

        Button permissionButton = new Button(this);
        permissionButton.setText(R.string.perf_grant_permission);
        permissionButton.setAllCaps(false);
        permissionButton.setMinHeight(Ui.dp(this, Ui.TOUCH_MIN_DP));
        permissionButton.setMinimumHeight(Ui.dp(this, Ui.TOUCH_MIN_DP));
        permissionButton.setOnClickListener(v -> requestStorageAccess());
        permissionButton.setTag("permission");
        root.addView(permissionButton, matchWrap());
        final Button permButton = permissionButton;

        overviewCards = new LinearLayout(this);
        overviewCards.setOrientation(LinearLayout.VERTICAL);
        LinearLayout row1 = new LinearLayout(this);
        row1.setOrientation(LinearLayout.HORIZONTAL);
        fpsCard = new MetricCard(this, getString(R.string.perf_metric_avg_fps));
        p1Card = new MetricCard(this, getString(R.string.perf_metric_p1));
        row1.addView(fpsCard, halfWidth(Ui.SPACE_SM));
        row1.addView(p1Card, halfWidth(0));
        LinearLayout row2 = new LinearLayout(this);
        row2.setOrientation(LinearLayout.HORIZONTAL);
        p01Card = new MetricCard(this, getString(R.string.perf_metric_p01));
        stabilityCard = new MetricCard(this, getString(R.string.perf_metric_stability));
        row2.addView(p01Card, halfWidth(Ui.SPACE_SM));
        row2.addView(stabilityCard, halfWidth(0));
        overviewCards.addView(row1, matchWrap());
        overviewCards.addView(row2, matchWrap());

        LinearLayout chipRow = new LinearLayout(this);
        chipRow.setOrientation(LinearLayout.HORIZONTAL);
        chipRow.setGravity(Gravity.CENTER_VERTICAL);
        TextView chipLabel = new TextView(this);
        chipLabel.setText(R.string.perf_bottleneck_label);
        chipLabel.setTextColor(Ui.TEXT_SECONDARY);
        chipLabel.setTextSize(TypedValue.COMPLEX_UNIT_SP, Ui.TYPE_BODY);
        chipRow.addView(chipLabel);
        bottleneckChip = Widgets.chip(this, "", Ui.ACCENT);
        LinearLayout.LayoutParams chipParams = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        chipParams.leftMargin = Ui.dp(this, Ui.SPACE_SM);
        chipRow.addView(bottleneckChip, chipParams);
        overviewCards.addView(chipRow, withTopMargin(Ui.SPACE_MD));

        TextView disclaimer = new TextView(this);
        disclaimer.setText(R.string.perf_bottleneck_disclaimer);
        disclaimer.setTextColor(Ui.TEXT_SECONDARY);
        disclaimer.setTextSize(TypedValue.COMPLEX_UNIT_SP, Ui.TYPE_CAPTION);
        overviewCards.addView(disclaimer, withTopMargin(Ui.SPACE_XS));

        sourceCaption = new TextView(this);
        sourceCaption.setTextColor(Ui.TEXT_SECONDARY);
        sourceCaption.setTextSize(TypedValue.COMPLEX_UNIT_SP, Ui.TYPE_CAPTION);
        overviewCards.addView(sourceCaption, withTopMargin(Ui.SPACE_SM));

        root.addView(overviewCards, matchWrap());

        overviewBanner.setTag("banner");
        permissionButtonRef = permButton;
        return scroll;
    }

    private Button permissionButtonRef;

    private View buildChartScreen() {
        ScrollView scroll = baseScroll();
        LinearLayout root = verticalRoot(scroll);

        chartBanner = Widgets.statusBanner(this, "", Ui.WARN);
        root.addView(chartBanner);

        chartView = new ChartView(this);
        LinearLayout.LayoutParams chartParams = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, Ui.dp(this, 220));
        chartParams.topMargin = Ui.dp(this, Ui.SPACE_MD);
        root.addView(chartView, chartParams);

        chartCaption = new TextView(this);
        chartCaption.setTextColor(Ui.TEXT_SECONDARY);
        chartCaption.setTextSize(TypedValue.COMPLEX_UNIT_SP, Ui.TYPE_CAPTION);
        root.addView(chartCaption, withTopMargin(Ui.SPACE_SM));
        return scroll;
    }

    private View buildBottleneckScreen() {
        ScrollView scroll = baseScroll();
        LinearLayout root = verticalRoot(scroll);

        bottleneckBanner = Widgets.statusBanner(this, "", Ui.WARN);
        root.addView(bottleneckBanner);

        String[] keys = {"cpu-bound", "gpu-bound", "memory-bound", "shader-compile", "mixed"};
        int[] labels = {R.string.perf_bottleneck_cpu, R.string.perf_bottleneck_gpu,
                R.string.perf_bottleneck_memory, R.string.perf_bottleneck_shader_compile,
                R.string.perf_bottleneck_mixed};
        int[] descs = {R.string.perf_bn_cpu_desc, R.string.perf_bn_gpu_desc,
                R.string.perf_bn_memory_desc, R.string.perf_bn_shader_desc,
                R.string.perf_bn_mixed_desc};
        int[] colors = {Ui.WARN, Ui.BAD, Ui.ACCENT, Ui.GOOD, Ui.TEXT_PRIMARY};
        bottleneckRows = new LinearLayout[keys.length];
        for (int i = 0; i < keys.length; i++) {
            LinearLayout row = new LinearLayout(this);
            row.setOrientation(LinearLayout.HORIZONTAL);
            row.setGravity(Gravity.CENTER_VERTICAL);
            row.setBackground(Ui.surface(this, Ui.SURFACE));
            int pad = Ui.dp(this, Ui.SPACE_MD);
            row.setPadding(pad, pad, pad, pad);
            View dot = new View(this);
            android.graphics.drawable.GradientDrawable dotBg = Ui.surface(this, colors[i]);
            dotBg.setCornerRadius(Ui.dp(this, 6));
            dot.setBackground(dotBg);
            row.addView(dot, new LinearLayout.LayoutParams(Ui.dp(this, 12), Ui.dp(this, 12)));
            LinearLayout textCol = new LinearLayout(this);
            textCol.setOrientation(LinearLayout.VERTICAL);
            TextView label = new TextView(this);
            label.setText(labels[i]);
            label.setTextColor(Ui.TEXT_PRIMARY);
            label.setTextSize(TypedValue.COMPLEX_UNIT_SP, Ui.TYPE_BODY);
            label.setTypeface(Typeface.DEFAULT_BOLD);
            label.setContentDescription(getString(labels[i]));
            textCol.addView(label);
            TextView desc = new TextView(this);
            desc.setText(descs[i]);
            desc.setTextColor(Ui.TEXT_SECONDARY);
            desc.setTextSize(TypedValue.COMPLEX_UNIT_SP, Ui.TYPE_CAPTION);
            textCol.addView(desc);
            LinearLayout.LayoutParams textParams = new LinearLayout.LayoutParams(0,
                    ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
            textParams.leftMargin = Ui.dp(this, Ui.SPACE_MD);
            row.addView(textCol, textParams);
            row.setTag(keys[i]);
            bottleneckRows[i] = row;
            LinearLayout.LayoutParams rowParams = matchWrap();
            rowParams.topMargin = Ui.dp(this, Ui.SPACE_SM);
            root.addView(row, rowParams);
        }

        TextView hint = new TextView(this);
        hint.setText(R.string.perf_bn_screen_hint);
        hint.setTextColor(Ui.TEXT_SECONDARY);
        hint.setTextSize(TypedValue.COMPLEX_UNIT_SP, Ui.TYPE_CAPTION);
        hint.setPadding(0, Ui.dp(this, Ui.SPACE_MD), 0, 0);
        root.addView(hint, matchWrap());
        return scroll;
    }

    private View buildConfigScreen() {
        ScrollView scroll = baseScroll();
        LinearLayout root = verticalRoot(scroll);

        configBanner = Widgets.statusBanner(this, "", Ui.WARN);
        root.addView(configBanner);

        configBody = new TextView(this);
        configBody.setTypeface(Typeface.MONOSPACE);
        configBody.setTextColor(Ui.TEXT_PRIMARY);
        configBody.setTextSize(TypedValue.COMPLEX_UNIT_SP, Ui.TYPE_CAPTION);
        configBody.setBackground(Ui.surface(this, Ui.SURFACE));
        int pad = Ui.dp(this, Ui.SPACE_MD);
        configBody.setPadding(pad, pad, pad, pad);
        root.addView(configBody, withTopMargin(Ui.SPACE_MD));

        TextView hint = new TextView(this);
        hint.setText(R.string.perf_config_screen_hint);
        hint.setTextColor(Ui.TEXT_SECONDARY);
        hint.setTextSize(TypedValue.COMPLEX_UNIT_SP, Ui.TYPE_CAPTION);
        hint.setPadding(0, Ui.dp(this, Ui.SPACE_MD), 0, 0);
        root.addView(hint, matchWrap());
        return scroll;
    }

    private View buildLogScreen() {
        ScrollView scroll = baseScroll();
        LinearLayout root = verticalRoot(scroll);

        logBanner = Widgets.statusBanner(this, "", Ui.WARN);
        root.addView(logBanner);

        LinearLayout filterRow = new LinearLayout(this);
        filterRow.setOrientation(LinearLayout.HORIZONTAL);
        String[] filterLabels = {getString(R.string.perf_log_filter_all),
                getString(R.string.perf_log_filter_warn),
                getString(R.string.perf_log_filter_error)};
        logFilterChips = new TextView[3];
        for (int i = 0; i < 3; i++) {
            TextView chip = Widgets.chip(this, filterLabels[i], Ui.TEXT_SECONDARY);
            chip.setMinHeight(Ui.dp(this, Ui.TOUCH_MIN_DP));
            chip.setGravity(Gravity.CENTER);
            chip.setClickable(true);
            chip.setFocusable(true);
            final int filter = i;
            chip.setOnClickListener(v -> {
                logFilter = filter;
                styleLogFilters();
                renderLogBody();
            });
            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(0,
                    Ui.dp(this, Ui.TOUCH_MIN_DP), 1f);
            if (i > 0) lp.leftMargin = Ui.dp(this, Ui.SPACE_SM);
            filterRow.addView(chip, lp);
            logFilterChips[i] = chip;
        }
        root.addView(filterRow, withTopMargin(Ui.SPACE_MD));
        styleLogFilters();

        logBody = new TextView(this);
        logBody.setTypeface(Typeface.MONOSPACE);
        logBody.setTextColor(Ui.TEXT_PRIMARY);
        logBody.setTextSize(TypedValue.COMPLEX_UNIT_SP, Ui.TYPE_CAPTION);
        logBody.setBackground(Ui.surface(this, Ui.SURFACE));
        int pad = Ui.dp(this, Ui.SPACE_MD);
        logBody.setPadding(pad, pad, pad, pad);
        root.addView(logBody, withTopMargin(Ui.SPACE_SM));
        return scroll;
    }

    private void styleLogFilters() {
        for (int i = 0; i < 3; i++) {
            logFilterChips[i].setTextColor(i == logFilter ? Ui.ACCENT : Ui.TEXT_SECONDARY);
            logFilterChips[i].setTypeface(i == logFilter
                    ? Typeface.DEFAULT_BOLD : Typeface.DEFAULT);
        }
    }

    private ScrollView baseScroll() {
        ScrollView scroll = new ScrollView(this);
        scroll.setBackgroundColor(Ui.BG);
        scroll.setFillViewport(true);
        return scroll;
    }

    private LinearLayout verticalRoot(ScrollView scroll) {
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        int pad = Ui.dp(this, Ui.SPACE_XL);
        root.setPadding(pad, pad, pad, pad);
        scroll.addView(root, new ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        return root;
    }

    private LinearLayout.LayoutParams matchWrap() {
        return new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
    }

    private LinearLayout.LayoutParams halfWidth(int rightMargin) {
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(0,
                ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        lp.rightMargin = Ui.dp(this, rightMargin);
        return lp;
    }

    private LinearLayout.LayoutParams withTopMargin(int dp) {
        LinearLayout.LayoutParams lp = matchWrap();
        lp.topMargin = Ui.dp(this, dp);
        return lp;
    }

    private void toggleDemoMode() {
        demoMode = !demoMode;
        demoButton.setText(demoMode ? R.string.perf_demo_on : R.string.perf_demo_off);
        handler.removeCallbacks(refreshTask);
        refresh();
    }

    private void refresh() {
        handler.removeCallbacks(refreshTask);
        try {
            if (demoMode) {
                renderDemo();
            } else {
                if (!renderLive()) {
                    handler.postDelayed(refreshTask, REFRESH_INTERVAL_MS);
                }
            }
        } catch (Exception e) {
            setBanner(overviewBanner, getString(R.string.perf_state_error) + "\n" + e, Ui.BAD);
        }
    }

    private void renderDemo() {
        TelemetryData d = TelemetryParser.parse(DemoData.telemetryJson());
        setBanner(overviewBanner, getString(R.string.perf_demo_banner), Ui.WARN);
        permissionButtonRef.setVisibility(View.GONE);
        overviewCards.setVisibility(View.VISIBLE);
        if (d != null) fillOverview(d, getString(R.string.perf_demo_source));
        setBanner(chartBanner, getString(R.string.perf_demo_banner), Ui.WARN);
        chartView.setVisibility(View.VISIBLE);
        chartView.setData(DemoData.frameTimesMs());
        chartCaption.setText(R.string.perf_chart_caption_demo);
        setBanner(bottleneckBanner, getString(R.string.perf_demo_banner), Ui.WARN);
        highlightBottleneck(d == null ? null : d.bottleneck);
        setBanner(configBanner, getString(R.string.perf_demo_banner), Ui.WARN);
        configBody.setText(DemoData.sampleConfText());
        configBody.setVisibility(View.VISIBLE);
        setBanner(logBanner, getString(R.string.perf_demo_banner), Ui.WARN);
        lastLogLines = DemoData.logLines();
        renderLogBody();
    }

    /** Returns true when no periodic refresh is needed (permission missing etc). */
    private boolean renderLive() {
        File base = new File(StorageSetup.DEFAULT_BASE);
        if (!hasStorageAccess()) {
            setBanner(overviewBanner,
                    getString(R.string.perf_state_no_permission) + "\n\n"
                            + getString(R.string.perf_state_no_permission_hint), Ui.WARN);
            permissionButtonRef.setVisibility(View.VISIBLE);
            overviewCards.setVisibility(View.GONE);
            setBanner(chartBanner, getString(R.string.perf_need_permission_generic), Ui.WARN);
            chartView.setData(null);
            chartCaption.setText(null);
            setBanner(bottleneckBanner, getString(R.string.perf_need_permission_generic), Ui.WARN);
            highlightBottleneck(null);
            setBanner(configBanner, getString(R.string.perf_need_permission_generic), Ui.WARN);
            configBody.setText(null);
            setBanner(logBanner, getString(R.string.perf_need_permission_generic), Ui.WARN);
            logBody.setText(null);
            return true;
        }
        permissionButtonRef.setVisibility(View.GONE);

        StringBuilder dirReason = new StringBuilder();
        if (!StorageSetup.ensureLtwDirs(base, dirReason)) {
            setBanner(overviewBanner,
                    getString(R.string.perf_state_no_dirs) + "\n" + dirReason, Ui.BAD);
            return false;
        }
        LtwConfig.ensureDefaultConf(base, new StringBuilder());

        TelemetryReader.Result result = TelemetryReader.readNewest(
                new File(StorageSetup.DEFAULT_BASE, "telemetry"));
        if (result.status == TelemetryReader.Status.NO_DATA) {
            result = TelemetryReader.read(candidatePaths());
        }
        switch (result.status) {
            case OK:
                overviewCards.setVisibility(View.VISIBLE);
                fillOverview(result.data, result.path);
                break;
            case NO_DATA:
                overviewCards.setVisibility(View.GONE);
                showNoDataWithProbe(base);
                break;
            case INVALID:
                overviewCards.setVisibility(View.GONE);
                setBanner(overviewBanner,
                        getString(R.string.perf_state_invalid) + "\n\n"
                                + getString(R.string.perf_state_invalid_hint, result.path), Ui.WARN);
                break;
        }

        boolean hasData = result.status == TelemetryReader.Status.OK;
        setBanner(chartBanner, hasData
                ? getString(R.string.perf_chart_placeholder)
                : getString(R.string.perf_state_no_data), Ui.WARN);
        chartView.setVisibility(View.GONE);
        chartView.setData(null);
        chartCaption.setText(null);

        setBanner(bottleneckBanner, hasData
                ? getString(R.string.perf_file_read_from, result.path)
                : getString(R.string.perf_state_no_data), hasData ? Ui.GOOD : Ui.WARN);
        highlightBottleneck(hasData ? result.data.bottleneck : null);

        String conf = readTextTail(new File(base, "ltw.conf"), 8192);
        if (conf != null) {
            setBanner(configBanner, getString(R.string.perf_config_read_from,
                    new File(base, "ltw.conf").getPath()), Ui.GOOD);
            configBody.setVisibility(View.VISIBLE);
            configBody.setText(conf);
        } else {
            setBanner(configBanner, getString(R.string.perf_config_missing), Ui.WARN);
            configBody.setVisibility(View.GONE);
            configBody.setText(null);
        }

        String log = readTextTail(new File(new File(base, "logs"), "ltw.log"), LOG_TAIL_BYTES);
        if (log != null) {
            setBanner(logBanner, getString(R.string.perf_log_screen_hint), Ui.GOOD);
            lastLogLines = log.split("\n");
        } else {
            setBanner(logBanner, getString(R.string.perf_log_missing), Ui.WARN);
            lastLogLines = null;
        }
        renderLogBody();
        return false;
    }

    private void fillOverview(TelemetryData d, String source) {
        fpsCard.setValue(String.format(java.util.Locale.US, "%.1f", d.avgFps));
        fpsCard.setValueColor(Ui.TEXT_PRIMARY);
        p1Card.setValue(String.format(java.util.Locale.US, "%.1f", d.fpsP1));
        p1Card.setValueColor(Ui.GOOD);
        p01Card.setValue(String.format(java.util.Locale.US, "%.1f", d.fpsP01));
        p01Card.setValueColor(Ui.WARN);
        stabilityCard.setValue(String.format(java.util.Locale.US, "%.1f", d.stability));
        stabilityCard.setValueColor(d.stability >= 70 ? Ui.GOOD
                : d.stability >= 40 ? Ui.WARN : Ui.BAD);
        bottleneckChip.setText(bottleneckText(d.bottleneck));
        sourceCaption.setText(getString(R.string.perf_file_read_from, source));
    }

    private void highlightBottleneck(String key) {
        for (LinearLayout row : bottleneckRows) {
            boolean active = row.getTag().equals(key);
            row.setBackground(Ui.surface(this, active ? Ui.SURFACE_HIGH : Ui.SURFACE));
        }
    }

    private void renderLogBody() {
        if (lastLogLines == null) {
            logBody.setVisibility(View.GONE);
            logBody.setText(null);
            return;
        }
        logBody.setVisibility(View.VISIBLE);
        StringBuilder sb = new StringBuilder();
        int shown = 0;
        for (String line : lastLogLines) {
            if (line.length() == 0) continue;
            if (logFilter == LOG_FILTER_WARN && !line.contains("[WARN]")) continue;
            if (logFilter == LOG_FILTER_ERROR && !line.contains("[ERROR]")) continue;
            sb.append(line).append('\n');
            shown++;
        }
        if (shown == 0) sb.append(getString(R.string.perf_log_empty_filter));
        logBody.setText(sb);
    }

    private void showNoDataWithProbe(File base) {
        StringBuilder reason = new StringBuilder();
        if (!StorageSetup.probeWrite(base, reason)) {
            setBanner(overviewBanner,
                    getString(R.string.perf_state_no_data) + "\n\n"
                            + getString(R.string.perf_probe_failed_hint,
                            StorageSetup.DEFAULT_BASE, reason.toString()) + "\n\n"
                            + getString(R.string.perf_launcher_guidance) + "\n\n"
                            + getString(R.string.perf_unverified_note), Ui.BAD);
        } else {
            setBanner(overviewBanner,
                    getString(R.string.perf_state_no_data) + "\n\n"
                            + getString(R.string.perf_state_no_data_hint), Ui.WARN);
        }
    }

    private void setBanner(TextView banner, CharSequence text, int color) {
        banner.setText(text);
        banner.setTextColor(color);
    }

    private static String[] candidatePaths() {
        return new String[]{PRIMARY_PATH, ALT_PATH};
    }

    private static String readTextTail(File file, int maxBytes) {
        if (!file.isFile() || !file.canRead()) return null;
        FileInputStream in = null;
        try {
            long length = file.length();
            long skip = Math.max(0, length - maxBytes);
            in = new FileInputStream(file);
            if (skip > 0 && in.skip(skip) != skip) return null;
            byte[] buffer = new byte[(int) Math.min(length, maxBytes)];
            int read = 0;
            while (read < buffer.length) {
                int n = in.read(buffer, read, buffer.length - read);
                if (n < 0) break;
                read += n;
            }
            return new String(buffer, 0, read, "UTF-8");
        } catch (IOException e) {
            return null;
        } finally {
            if (in != null) {
                try {
                    in.close();
                } catch (IOException ignored) {
                }
            }
        }
    }

    private String bottleneckText(String bottleneck) {
        if (bottleneck == null) return getString(R.string.perf_bottleneck_unknown);
        if ("shader-compile".equals(bottleneck))
            return getString(R.string.perf_bottleneck_shader_compile);
        if ("memory-bound".equals(bottleneck))
            return getString(R.string.perf_bottleneck_memory);
        if ("gpu-bound".equals(bottleneck))
            return getString(R.string.perf_bottleneck_gpu);
        if ("cpu-bound".equals(bottleneck))
            return getString(R.string.perf_bottleneck_cpu);
        if ("mixed".equals(bottleneck))
            return getString(R.string.perf_bottleneck_mixed);
        return getString(R.string.perf_bottleneck_unknown);
    }

    private boolean hasStorageAccess() {
        if (Build.VERSION.SDK_INT >= 30) {
            return Environment.isExternalStorageManager();
        }
        return checkPermission("android.permission.READ_EXTERNAL_STORAGE",
                android.os.Process.myPid(), android.os.Process.myUid())
                == PackageManager.PERMISSION_GRANTED;
    }

    private void requestStorageAccess() {
        if (Build.VERSION.SDK_INT >= 30) {
            try {
                startActivity(new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,
                        Uri.fromParts("package", getPackageName(), null)));
            } catch (Exception e) {
                startActivity(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION));
            }
        } else if (Build.VERSION.SDK_INT >= 23) {
            requestPermissions(new String[]{"android.permission.READ_EXTERNAL_STORAGE"},
                    REQUEST_LEGACY_STORAGE);
        }
        handler.removeCallbacks(refreshTask);
        handler.postDelayed(refreshTask, 500L);
    }
}

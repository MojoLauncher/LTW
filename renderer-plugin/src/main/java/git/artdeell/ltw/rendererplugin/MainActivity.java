package git.artdeell.ltw.rendererplugin;

import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.os.Handler;
import android.os.Looper;
import android.provider.Settings;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import git.artdeell.ltw.rendererplugin.telemetry.LtwConfig;
import git.artdeell.ltw.rendererplugin.telemetry.StorageSetup;
import git.artdeell.ltw.rendererplugin.telemetry.TelemetryData;
import git.artdeell.ltw.rendererplugin.telemetry.TelemetryReader;

public class MainActivity extends Activity {

    private static final long REFRESH_INTERVAL_MS = 1000L;
    private static final int REQUEST_LEGACY_STORAGE = 1;
    private static final String PRIMARY_PATH = "/sdcard/Documents/LTW/telemetry.json";
    private static final String ALT_PATH = "/sdcard/LTW/telemetry.json";

    private TextView metricsView;
    private TextView statusView;
    private Button permissionButton;
    private final Handler handler = new Handler(Looper.getMainLooper());
    private final Runnable refreshTask = new Runnable() {
        @Override
        public void run() {
            refresh();
        }
    };

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(buildContentView());
        refresh();
    }

    @Override
    protected void onResume() {
        super.onResume();
        handler.postDelayed(refreshTask, REFRESH_INTERVAL_MS);
    }

    @Override
    protected void onPause() {
        super.onPause();
        handler.removeCallbacks(refreshTask);
    }

    private ViewGroup buildContentView() {
        ScrollView scroll = new ScrollView(this);
        scroll.setBackgroundColor(0xFF121212);
        scroll.setFillViewport(true);
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        int pad = dp(20);
        root.setPadding(pad, pad, pad, pad);
        scroll.addView(root);

        TextView title = new TextView(this);
        title.setText(R.string.perf_title);
        title.setTextColor(0xFFE0E0E0);
        title.setTextSize(TypedValue.COMPLEX_UNIT_SP, 22);
        title.setPadding(0, 0, 0, dp(16));
        root.addView(title);

        metricsView = new TextView(this);
        metricsView.setTextColor(0xFFE0E0E0);
        metricsView.setTextSize(TypedValue.COMPLEX_UNIT_SP, 16);
        metricsView.setLineSpacing(dp(4), 1.0f);
        metricsView.setVisibility(android.view.View.GONE);
        root.addView(metricsView);

        statusView = new TextView(this);
        statusView.setTextColor(0xFFFFB74D);
        statusView.setTextSize(TypedValue.COMPLEX_UNIT_SP, 15);
        statusView.setLineSpacing(dp(4), 1.0f);
        root.addView(statusView);

        permissionButton = new Button(this);
        permissionButton.setText(R.string.perf_grant_permission);
        permissionButton.setOnClickListener(v -> requestStorageAccess());
        LinearLayout.LayoutParams bp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        bp.topMargin = dp(16);
        permissionButton.setLayoutParams(bp);
        permissionButton.setVisibility(android.view.View.GONE);
        root.addView(permissionButton);
        return scroll;
    }

    private void refresh() {
        try {
            if (!hasStorageAccess()) {
                showState(getString(R.string.perf_state_no_permission),
                        getString(R.string.perf_state_no_permission_hint));
                permissionButton.setVisibility(android.view.View.VISIBLE);
            } else {
                permissionButton.setVisibility(android.view.View.GONE);
                java.io.File base = new java.io.File(StorageSetup.DEFAULT_BASE);
                StringBuilder dirReason = new StringBuilder();
                if (!StorageSetup.ensureLtwDirs(base, dirReason)) {
                    showState(getString(R.string.perf_state_no_dirs), dirReason.toString());
                    handler.postDelayed(refreshTask, REFRESH_INTERVAL_MS);
                    return;
                }
                StringBuilder confReason = new StringBuilder();
                LtwConfig.ensureDefaultConf(base, confReason);
                TelemetryReader.Result result = TelemetryReader.readNewest(
                        new java.io.File(StorageSetup.DEFAULT_BASE, "telemetry"));
                if (result.status == TelemetryReader.Status.NO_DATA) {
                    result = TelemetryReader.read(candidatePaths());
                }
                switch (result.status) {
                    case OK:
                        showMetrics(result);
                        break;
                    case NO_DATA:
                        showNoDataWithProbe();
                        break;
                    case INVALID:
                        showState(getString(R.string.perf_state_invalid),
                                getString(R.string.perf_state_invalid_hint, result.path));
                        break;
                }
            }
        } catch (Exception e) {
            showState(getString(R.string.perf_state_error),
                    String.valueOf(e));
        }
        handler.postDelayed(refreshTask, REFRESH_INTERVAL_MS);
    }

    private static String[] candidatePaths() {
        return new String[]{PRIMARY_PATH, ALT_PATH};
    }

    private void showNoDataWithProbe() {
        StringBuilder reason = new StringBuilder();
        java.io.File base = new java.io.File(StorageSetup.DEFAULT_BASE);
        if (!StorageSetup.probeWrite(base, reason)) {
            showState(getString(R.string.perf_state_no_data),
                    getString(R.string.perf_probe_failed_hint,
                            StorageSetup.DEFAULT_BASE, reason.toString()) + "\n\n"
                            + getString(R.string.perf_launcher_guidance) + "\n\n"
                            + getString(R.string.perf_unverified_note));
        } else {
            showState(getString(R.string.perf_state_no_data),
                    getString(R.string.perf_state_no_data_hint));
        }
    }

    private void showMetrics(TelemetryReader.Result result) {
        TelemetryData d = result.data;
        metricsView.setVisibility(android.view.View.VISIBLE);
        StringBuilder sb = new StringBuilder();
        sb.append(String.format(java.util.Locale.US, "%.1f", d.avgFps))
          .append(" FPS trung bình\n");
        sb.append(String.format(java.util.Locale.US, "%.1f", d.fpsP1))
          .append("  1% low\n");
        sb.append(String.format(java.util.Locale.US, "%.1f", d.fpsP01))
          .append("  0.1% low\n");
        sb.append(String.format(java.util.Locale.US, "%.1f", d.stability))
          .append("  điểm ổn định\n");
        sb.append('\n')
          .append(getString(R.string.perf_bottleneck_label))
          .append(' ')
          .append(bottleneckText(d.bottleneck))
          .append('\n')
          .append(getString(R.string.perf_bottleneck_disclaimer));
        metricsView.setText(sb);
        statusView.setText(getString(R.string.perf_file_read_from, result.path));
        statusView.setTextColor(0xFF81C784);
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

    private void showState(String state, String hint) {
        metricsView.setVisibility(android.view.View.GONE);
        statusView.setTextColor(0xFFFFB74D);
        statusView.setText(state + "\n\n" + hint);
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

    private int dp(int value) {
        return (int) (value * getResources().getDisplayMetrics().density);
    }
}

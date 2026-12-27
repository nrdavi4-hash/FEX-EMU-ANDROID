package com.davi.fexemu;

import android.app.Activity;
import android.os.Debug;
import android.os.Handler;
import android.os.Looper;
import android.os.Process;
import android.os.SystemClock;
import android.view.Choreographer;
import android.widget.TextView;
import java.util.Locale;

/**
 * Lightweight Android-side diagnostics HUD.
 * FPS is explicitly the dashboard/UI frame cadence, not guest-game FPS.
 */
public final class PerformanceHud implements Choreographer.FrameCallback {
    private final Activity activity;
    private final TextView output;
    private final Handler handler = new Handler(Looper.getMainLooper());
    private boolean active;
    private long frameCount;
    private long frameSamples;
    private long frameTimeTotalNs;
    private long lastFrameNs;
    private long lastWallMs;
    private long lastCpuMs;

    private final Runnable refresh = new Runnable() {
        @Override public void run() {
            if (!active) return;
            final long nowWall = SystemClock.elapsedRealtime();
            final long nowCpu = Process.getElapsedCpuTime();
            final long elapsed = Math.max(1L, nowWall - lastWallMs);
            final long cpuDelta = Math.max(0L, nowCpu - lastCpuMs);
            final double cpuPercent = (cpuDelta * 100.0 / elapsed)
                    / Math.max(1, Runtime.getRuntime().availableProcessors());
            final double fps = frameCount * 1000.0 / elapsed;
            final double frameMs = frameSamples == 0 ? 0.0
                    : (frameTimeTotalNs / (double) frameSamples) / 1_000_000.0;

            Debug.MemoryInfo memory = new Debug.MemoryInfo();
            Debug.getMemoryInfo(memory);
            final double pssMb = memory.getTotalPss() / 1024.0;
            final Runtime runtime = Runtime.getRuntime();
            final double javaHeapMb = (runtime.totalMemory() - runtime.freeMemory())
                    / (1024.0 * 1024.0);

            output.setText(String.format(Locale.US,
                    "FPS UI: %.1f   |   Frame time UI: %.2f ms\n"
                    + "CPU do processo: %.1f%%   |   RAM PSS: %.1f MB\n"
                    + "Heap Java: %.1f MB   |   Núcleos lógicos: %d\n"
                    + "GPU: Vulkan (uso não exposto pelo Android)\n"
                    + "FPS DO JOGO: N/D — VideoOut ainda não está ligado ao renderizador",
                    fps, frameMs, cpuPercent, pssMb, javaHeapMb,
                    Runtime.getRuntime().availableProcessors()));

            frameCount = 0;
            frameSamples = 0;
            frameTimeTotalNs = 0;
            lastWallMs = nowWall;
            lastCpuMs = nowCpu;
            handler.postDelayed(this, 1000L);
        }
    };

    public PerformanceHud(Activity activity, TextView output) {
        this.activity = activity;
        this.output = output;
        output.setText("HUD aguardando início da atividade…");
    }

    public void start() {
        if (active) return;
        active = true;
        frameCount = 0;
        frameSamples = 0;
        frameTimeTotalNs = 0;
        lastFrameNs = 0;
        lastWallMs = SystemClock.elapsedRealtime();
        lastCpuMs = Process.getElapsedCpuTime();
        Choreographer.getInstance().postFrameCallback(this);
        handler.postDelayed(refresh, 1000L);
    }

    public void stop() {
        active = false;
        Choreographer.getInstance().removeFrameCallback(this);
        handler.removeCallbacks(refresh);
    }

    @Override public void doFrame(long frameTimeNanos) {
        if (!active) return;
        frameCount++;
        if (lastFrameNs != 0 && frameTimeNanos >= lastFrameNs) {
            frameTimeTotalNs += frameTimeNanos - lastFrameNs;
            frameSamples++;
        }
        lastFrameNs = frameTimeNanos;
        Choreographer.getInstance().postFrameCallback(this);
    }
}

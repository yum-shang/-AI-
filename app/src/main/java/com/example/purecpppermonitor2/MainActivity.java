package com.example.purecpppermonitor2;

import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.widget.TextView;
import androidx.appcompat.app.AppCompatActivity;

import java.util.concurrent.atomic.AtomicBoolean;

public class MainActivity extends AppCompatActivity {
    private TextView tvCpu, tvPss, tvUss, tvTempBat, tvTempSoc;
    private TextView[] tvCurFreq = new TextView[4];
    private Handler handler = new Handler(Looper.getMainLooper());
    private Runnable periodicTask;
    private final AtomicBoolean isActive = new AtomicBoolean(true);

    static {
        System.loadLibrary("purecpppermonitor2");
    }

    public native float getCpuUsageNative();
    public native float getMemoryPssNative();
    public native float getMemoryUssNative();
    public native float getBatteryTempNative();
    public native float getSocTempNative();
    public native long getCurFrequencyNative(int core);

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        tvCpu = findViewById(R.id.tv_cpu);
        tvPss = findViewById(R.id.tv_memory);
        tvUss = findViewById(R.id.tv_uss);
        tvTempBat = findViewById(R.id.tv_temp_bat);
        tvTempSoc = findViewById(R.id.tv_temp_soc);
        tvCurFreq[0] = findViewById(R.id.tv_cur_freq0);
        tvCurFreq[1] = findViewById(R.id.tv_cur_freq1);
        tvCurFreq[2] = findViewById(R.id.tv_cur_freq2);
        tvCurFreq[3] = findViewById(R.id.tv_cur_freq3);

        periodicTask = new Runnable() {
            @Override
            public void run() {
                new Thread(() -> {
                    float cpu = getCpuUsageNative();
                    float pss = getMemoryPssNative();
                    float uss = getMemoryUssNative();
                    float tempBat = getBatteryTempNative();
                    float tempSoc = getSocTempNative();
                    long[] freqs = new long[4];
                    for (int i = 0; i < 4; i++) {
                        freqs[i] = getCurFrequencyNative(i);
                    }
                    if (!isActive.get() || isFinishing() || isDestroyed()) return;
                    runOnUiThread(() -> {
                        if (!isActive.get() || isFinishing() || isDestroyed()) return;
                        tvCpu.setText(String.format("CPU: %.1f%%", cpu));
                        tvPss.setText(String.format("PSS: %.1f MB", pss));
                        tvUss.setText(String.format("USS: %.1f MB", uss));
                        tvTempBat.setText(String.format("BAT TEMP: %.1f\u00b0C", tempBat));
                        tvTempSoc.setText(String.format("SOC TEMP: %.1f\u00b0C", tempSoc));
                        for (int i = 0; i < 4; i++) {
                            tvCurFreq[i].setText(
                                freqs[i] >= 0
                                    ? String.format("CORE%d: %d MHz", i, freqs[i])
                                    : String.format("CORE%d: N/A", i));
                        }
                    });
                }).start();
                if (isActive.get() && !isFinishing() && !isDestroyed()) {
                    handler.postDelayed(this, 1000);
                }
            }
        };
        handler.post(periodicTask);
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        isActive.set(false);
        handler.removeCallbacks(periodicTask);
    }
}
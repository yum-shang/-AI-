package com.example.purecpppermonitor2;

import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.widget.TextView;
import androidx.appcompat.app.AppCompatActivity;

import java.util.concurrent.atomic.AtomicBoolean;

public class MainActivity extends AppCompatActivity {
    private TextView tvCpu, tvPss, tvUss, tvTempBat, tvTempSoc;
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

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        tvCpu = findViewById(R.id.tv_cpu);
        tvPss = findViewById(R.id.tv_memory);
        tvUss = findViewById(R.id.tv_uss);
        tvTempBat = findViewById(R.id.tv_temp_bat);
        tvTempSoc = findViewById(R.id.tv_temp_soc);

        periodicTask = new Runnable() {
            @Override
            public void run() {
                new Thread(() -> {
                    float cpu = getCpuUsageNative();
                    float pss = getMemoryPssNative();
                    float uss = getMemoryUssNative();
                    float tempBat = getBatteryTempNative();
                    float tempSoc = getSocTempNative();
                    if (!isActive.get() || isFinishing() || isDestroyed()) return;
                    runOnUiThread(() -> {
                        if (!isActive.get() || isFinishing() || isDestroyed()) return;
                        tvCpu.setText(String.format("CPU: %.1f%%", cpu));
                        tvPss.setText(String.format("PSS: %.1f MB", pss));
                        tvUss.setText(String.format("USS: %.1f MB", uss));
                        tvTempBat.setText(String.format("BAT TEMP: %.1f\u00b0C", tempBat));
                        tvTempSoc.setText(String.format("SOC TEMP: %.1f\u00b0C", tempSoc));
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
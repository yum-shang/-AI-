package com.example.purecpppermonitor2;

import android.graphics.Color;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.widget.TextView;

import androidx.appcompat.app.AppCompatActivity;

import com.github.mikephil.charting.charts.LineChart;
import com.github.mikephil.charting.components.Description;
import com.github.mikephil.charting.components.Legend;
import com.github.mikephil.charting.components.XAxis;
import com.github.mikephil.charting.components.YAxis;
import com.github.mikephil.charting.data.Entry;
import com.github.mikephil.charting.data.LineData;
import com.github.mikephil.charting.data.LineDataSet;
import com.github.mikephil.charting.formatter.ValueFormatter;

import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.atomic.AtomicBoolean;

public class MainActivity extends AppCompatActivity {
    private TextView tvCpu, tvMemory, tvUss, tvTempBat, tvTempSoc;
    private TextView[] tvCurFreq = new TextView[4];

    private LineChart chartMemory;
    private LineChart chartTemp;
    private LineChart chartCpuFreq;

    private List<Entry>[] entriesMemory = new List[2];
    private List<Entry>[] entriesTemp = new List[2];
    private List<Entry>[] entriesCpuFreq = new List[4];

    private int dataIndex;

    private Handler handler = new Handler(Looper.getMainLooper());
    private Runnable periodicTask;
    private final AtomicBoolean isActive = new AtomicBoolean(true);

    private static final int MAX_DATA_POINTS = 60;
    private static final int[] MEMORY_COLORS = {
        Color.rgb(156, 39, 176),
        Color.rgb(255, 87, 34)
    };
    private static final int[] TEMP_COLORS = {
        Color.rgb(233, 30, 99),
        Color.rgb(255, 152, 0)
    };
    private static final int[] CPU_COLORS = {
        Color.rgb(244, 67, 54),
        Color.rgb(33, 150, 243),
        Color.rgb(76, 175, 80),
        Color.rgb(255, 152, 0)
    };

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
        tvMemory = findViewById(R.id.tv_memory);
        tvUss = findViewById(R.id.tv_uss);
        tvTempBat = findViewById(R.id.tv_temp_bat);
        tvTempSoc = findViewById(R.id.tv_temp_soc);
        tvCurFreq[0] = findViewById(R.id.tv_cur_freq0);
        tvCurFreq[1] = findViewById(R.id.tv_cur_freq1);
        tvCurFreq[2] = findViewById(R.id.tv_cur_freq2);
        tvCurFreq[3] = findViewById(R.id.tv_cur_freq3);

        chartMemory = findViewById(R.id.chart_memory);
        chartTemp = findViewById(R.id.chart_temp);
        chartCpuFreq = findViewById(R.id.chart_cpu_freq);

        for (int i = 0; i < 2; i++) {
            entriesMemory[i] = new ArrayList<>();
            entriesTemp[i] = new ArrayList<>();
        }
        for (int i = 0; i < 4; i++) {
            entriesCpuFreq[i] = new ArrayList<>();
        }

        setupChart(chartMemory, "MB", 0f, 258f, new String[]{"PSS", "USS"});
        setupChart(chartTemp, "\u00b0C", 0f, 100f, new String[]{"BAT", "SOC"});
        setupChart(chartCpuFreq, "MHz", 0f, 2000f, new String[]{"CORE0", "CORE1", "CORE2", "CORE3"});

        startMonitoring();
    }

    private void setupChart(LineChart chart, String unit, float min, float max, String[] labels) {
        Description description = new Description();
        description.setText("");
        chart.setDescription(description);
        chart.setDragEnabled(true);
        chart.setScaleEnabled(true);
        chart.setBackgroundColor(Color.TRANSPARENT);
        chart.getDescription().setEnabled(false);

        XAxis xAxis = chart.getXAxis();
        xAxis.setPosition(XAxis.XAxisPosition.BOTTOM);
        xAxis.setGranularity(1f);
        xAxis.setTextSize(9f);
        xAxis.setValueFormatter(new ValueFormatter() {
            @Override
            public String getFormattedValue(float value) {
                return String.valueOf((int) value);
            }
        });

        YAxis leftAxis = chart.getAxisLeft();
        leftAxis.setAxisMinimum(min);
        leftAxis.setAxisMaximum(max);
        leftAxis.setLabelCount(4, true);
        leftAxis.setTextSize(9f);

        YAxis rightAxis = chart.getAxisRight();
        rightAxis.setEnabled(false);

        Legend legend = chart.getLegend();
        legend.setTextSize(10f);
        legend.setFormSize(8f);
    }

    private void startMonitoring() {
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
                        tvMemory.setText(String.format("PSS: %.1f MB", pss));
                        tvUss.setText(String.format("USS: %.1f MB", uss));
                        tvTempBat.setText(String.format("BAT: %.1f\u00b0C", tempBat));
                        tvTempSoc.setText(String.format("SOC: %.1f\u00b0C", tempSoc));
                        for (int i = 0; i < 4; i++) {
                            tvCurFreq[i].setText(
                                freqs[i] >= 0
                                    ? String.format("CORE%d: %d MHz", i, freqs[i])
                                    : String.format("CORE%d: N/A", i));
                        }
                        updateChart(chartMemory, entriesMemory, MEMORY_COLORS, new String[]{"PSS", "USS"}, new float[]{pss, uss});
                        updateChart(chartTemp, entriesTemp, TEMP_COLORS, new String[]{"BAT", "SOC"}, new float[]{tempBat, tempSoc});
                        updateChartCpuFreq(freqs);
                        if (isActive.get() && !isFinishing() && !isDestroyed()) {
                            handler.postDelayed(periodicTask, 1000);
                        }
                    });
                }).start();
            }
        };
        handler.post(periodicTask);
    }

    private void updateChart(LineChart chart, List<Entry>[] entries, int[] colors, String[] labels, float[] values) {
        List<LineDataSet> dataSets = new ArrayList<>();
        for (int i = 0; i < values.length; i++) {
            if (values[i] >= 0) {
                entries[i].add(new Entry(dataIndex, values[i]));
            }
            while (entries[i].size() > MAX_DATA_POINTS) {
                entries[i].remove(0);
            }
            LineDataSet dataSet = new LineDataSet(entries[i], labels[i]);
            dataSet.setColor(colors[i]);
            dataSet.setCircleColor(colors[i]);
            dataSet.setCircleRadius(2f);
            dataSet.setLineWidth(1.5f);
            dataSet.setDrawValues(false);
            dataSet.setMode(LineDataSet.Mode.CUBIC_BEZIER);
            dataSet.setDrawCircles(false);
            dataSets.add(dataSet);
        }
        LineData lineData = new LineData(dataSets.toArray(new LineDataSet[0]));
        chart.setData(lineData);
        chart.notifyDataSetChanged();
        chart.invalidate();
        chart.moveViewToX(dataIndex > MAX_DATA_POINTS ? dataIndex - 1 : 0);
    }

    private void updateChartCpuFreq(long[] freqs) {
        List<LineDataSet> dataSets = new ArrayList<>();
        for (int i = 0; i < 4; i++) {
            if (freqs[i] >= 0) {
                entriesCpuFreq[i].add(new Entry(dataIndex, (float) freqs[i]));
            }
            while (entriesCpuFreq[i].size() > MAX_DATA_POINTS) {
                entriesCpuFreq[i].remove(0);
            }
            LineDataSet dataSet = new LineDataSet(entriesCpuFreq[i], "CORE" + i);
            dataSet.setColor(CPU_COLORS[i]);
            dataSet.setCircleColor(CPU_COLORS[i]);
            dataSet.setCircleRadius(2f);
            dataSet.setLineWidth(1.5f);
            dataSet.setDrawValues(false);
            dataSet.setMode(LineDataSet.Mode.CUBIC_BEZIER);
            dataSet.setDrawCircles(false);
            dataSets.add(dataSet);
        }
        dataIndex++;
        LineData lineData = new LineData(dataSets.toArray(new LineDataSet[0]));
        chartCpuFreq.setData(lineData);
        chartCpuFreq.notifyDataSetChanged();
        chartCpuFreq.invalidate();
        chartCpuFreq.moveViewToX(dataIndex > MAX_DATA_POINTS ? dataIndex - 1 : 0);
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        isActive.set(false);
        handler.removeCallbacks(periodicTask);
    }
}
#include <jni.h>
#include "perf_monitor.h"

extern "C" JNIEXPORT jfloat JNICALL
Java_com_example_purecpppermonitor2_MainActivity_getCpuUsageNative(JNIEnv *env, jobject /* this */) {
    return (jfloat) getCpuUsage();
}

extern "C" JNIEXPORT jfloat JNICALL
Java_com_example_purecpppermonitor2_MainActivity_getMemoryPssNative(JNIEnv *env, jobject /* this */) {
    return (jfloat) getMemoryPss();
}

extern "C" JNIEXPORT jfloat JNICALL
Java_com_example_purecpppermonitor2_MainActivity_getMemoryUssNative(JNIEnv *env, jobject /* this */) {
    return (jfloat) getMemoryUss();
}

extern "C" JNIEXPORT jfloat JNICALL
Java_com_example_purecpppermonitor2_MainActivity_getBatteryTempNative(JNIEnv *env, jobject /* this */) {
    return (jfloat) getBatteryTemp();
}

extern "C" JNIEXPORT jfloat JNICALL
Java_com_example_purecpppermonitor2_MainActivity_getSocTempNative(JNIEnv *env, jobject /* this */) {
    return (jfloat) getSocTemp();
}

extern "C" JNIEXPORT jlong JNICALL
Java_com_example_purecpppermonitor2_MainActivity_getCurFrequencyNative(JNIEnv *env, jobject /* this */, jint core) {
    return getCurFrequency(core);
}
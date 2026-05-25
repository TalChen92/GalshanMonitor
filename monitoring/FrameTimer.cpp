#include "FrameTimer.h"

#include <thread>
#include <ctime>

int FrameTimer::frameCount_ = 0;

FrameTimer::FrameTimer(InfluxReporter& reporter, int reportIntervalFrames)
    : reporter_(reporter), reportIntervalFrames_(reportIntervalFrames) {
    clock_gettime(CLOCK_MONOTONIC, &startTime_);
}

double FrameTimer::elapsedMs() const {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    double sec  = static_cast<double>(now.tv_sec  - startTime_.tv_sec);
    double nsec = static_cast<double>(now.tv_nsec - startTime_.tv_nsec);
    return sec * 1000.0 + nsec / 1.0e6;
}

FrameTimer::~FrameTimer() {
    double ms = elapsedMs();
    if (++frameCount_ % reportIntervalFrames_ != 0) return;

    int   batt = SystemMetrics::readBatteryPercent();
    float temp = SystemMetrics::readTemperatureCelsius();
    // Capture by value; reporter_ must outlive this thread (it's a singleton).
    InfluxReporter* rptr       = &reporter_;
    double          capturedMs = ms;
    std::thread([rptr, batt, temp, capturedMs]() {
        rptr->reportAll(batt, temp, capturedMs);
    }).detach();
}

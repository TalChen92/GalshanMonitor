#pragma once

class SystemMetrics {
public:
    // Returns battery percentage [0..100], or 100 if unavailable (emulator fallback).
    static int readBatteryPercent();

    // Returns temperature in degrees Celsius, or 25.0f if unavailable (emulator fallback).
    // Tries thermal_zone0/1 (millidegrees) then battery/temp (tenths of degrees).
    static float readTemperatureCelsius();

private:
    static bool readSysfsInt(const char* path, int& out);
};

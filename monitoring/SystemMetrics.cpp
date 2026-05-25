#include "SystemMetrics.h"

#include <fcntl.h>
#include <unistd.h>
#include <cstdlib>

bool SystemMetrics::readSysfsInt(const char* path, int& out) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) return false;
    char buf[16];
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n <= 0) return false;
    buf[n] = '\0';
    char* end;
    long val = strtol(buf, &end, 10);
    if (end == buf) return false;
    out = static_cast<int>(val);
    return true;
}

int SystemMetrics::readBatteryPercent() {
    int val;
    if (readSysfsInt("/sys/class/power_supply/battery/capacity", val))
        return val;
    return 100;  // emulator fallback
}

float SystemMetrics::readTemperatureCelsius() {
    int val;
    // Most SoCs: thermal_zone temp is in millidegrees Celsius
    if (readSysfsInt("/sys/class/thermal/thermal_zone0/temp", val))
        return val / 1000.0f;
    if (readSysfsInt("/sys/class/thermal/thermal_zone1/temp", val))
        return val / 1000.0f;
    // Some Samsung/Qualcomm devices: battery temp is in tenths of degrees
    if (readSysfsInt("/sys/class/power_supply/battery/temp", val))
        return val / 10.0f;
    return 25.0f;  // emulator fallback
}

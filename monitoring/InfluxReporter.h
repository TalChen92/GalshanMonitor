#pragma once

#include <string>
#include <cstdint>

// Sends InfluxDB v2 line protocol over a raw POSIX TCP socket.
// Each call opens a new connection, POSTs the data, then closes — fire-and-forget.
// Socket timeouts are set to 2 seconds so the caller is never blocked longer than that.
//
// Line protocol written by this reporter:
//   system,device=<tag> battery_pct=<N>i,temperature_c=<F> <ns_timestamp>
//   frame,device=<tag>  processing_ms=<F>                  <ns_timestamp>
class InfluxReporter {
public:
    InfluxReporter(const std::string& host,
                   int port,
                   const std::string& org,
                   const std::string& bucket,
                   const std::string& token,
                   const std::string& deviceTag = "phone1");

    // Send battery, temperature, and frame time in a single HTTP POST.
    void reportAll(int batteryPct, float temperatureC, double processingMs);

private:
    std::string host_;
    int         port_;
    std::string org_;
    std::string bucket_;
    std::string token_;
    std::string deviceTag_;

    static int64_t nowNanos();
    bool sendLineProtocol(const std::string& body);
    std::string buildHttpPost(const std::string& body) const;
};

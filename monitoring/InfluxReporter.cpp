#include "InfluxReporter.h"

#include <sys/socket.h>
#include <sys/time.h>
#include <netdb.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include <ctime>

InfluxReporter::InfluxReporter(const std::string& host,
                               int port,
                               const std::string& org,
                               const std::string& bucket,
                               const std::string& token,
                               const std::string& deviceTag)
    : host_(host), port_(port), org_(org), bucket_(bucket),
      token_(token), deviceTag_(deviceTag) {}

int64_t InfluxReporter::nowNanos() {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return static_cast<int64_t>(ts.tv_sec) * 1000000000LL + ts.tv_nsec;
}

std::string InfluxReporter::buildHttpPost(const std::string& body) const {
    std::string path = "/api/v2/write?org=" + org_
                     + "&bucket=" + bucket_
                     + "&precision=ns";
    std::string req;
    req  = "POST " + path + " HTTP/1.1\r\n";
    req += "Host: " + host_ + ":" + std::to_string(port_) + "\r\n";
    req += "Authorization: Token " + token_ + "\r\n";
    req += "Content-Type: text/plain; charset=utf-8\r\n";
    req += "Content-Length: " + std::to_string(body.size()) + "\r\n";
    req += "Connection: close\r\n";
    req += "\r\n";
    req += body;
    return req;
}

bool InfluxReporter::sendLineProtocol(const std::string& body) {
    struct addrinfo hints{};
    hints.ai_family   = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    struct addrinfo* res = nullptr;
    if (getaddrinfo(host_.c_str(), std::to_string(port_).c_str(), &hints, &res) != 0)
        return false;

    int fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (fd < 0) { freeaddrinfo(res); return false; }

    struct timeval tv{ 2, 0 };
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    if (connect(fd, res->ai_addr, res->ai_addrlen) < 0) {
        freeaddrinfo(res); close(fd); return false;
    }
    freeaddrinfo(res);

    std::string req = buildHttpPost(body);
    size_t sent = 0;
    while (sent < req.size()) {
        ssize_t n = write(fd, req.c_str() + sent, req.size() - sent);
        if (n <= 0) { close(fd); return false; }
        sent += n;
    }

    // Drain the response (HTTP 204 No Content) so the server flushes cleanly.
    char rbuf[256];
    read(fd, rbuf, sizeof(rbuf));

    close(fd);
    return true;
}

void InfluxReporter::reportAll(int batteryPct, float tempC, double procMs) {
    int64_t ts = nowNanos();
    char body[320];
    int n = snprintf(body, sizeof(body),
        "system,device=%s battery_pct=%di,temperature_c=%.3f %lld\n"
        "frame,device=%s processing_ms=%.3f %lld\n",
        deviceTag_.c_str(), batteryPct, (double)tempC, (long long)ts,
        deviceTag_.c_str(), procMs,              (long long)ts);
    if (n > 0 && n < static_cast<int>(sizeof(body)))
        sendLineProtocol(std::string(body, static_cast<size_t>(n)));
}

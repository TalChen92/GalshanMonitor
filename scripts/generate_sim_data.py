#!/usr/bin/env python3
"""
Streams live simulated data for 10 devices to InfluxDB.
One data point per device per minute for 14 hours (840 ticks).
Starts immediately from the current time.
"""

import math
import random
import time
import datetime
import urllib.request
import urllib.error

INFLUX_HOST     = "http://localhost:8086"
ORG             = "galshan"
BUCKET          = "android_metrics"
TOKEN           = "galshan-super-secret-token"
DURATION_HOURS  = 14
INTERVAL_S      = 60   # one point per minute

DEVICES = [
    {"ip": "192.168.1.101", "battery_start": 95,  "drain_rate": 4.0, "charge_hour": 12, "charge_rate": 20,
     "temp_base": 31, "temp_load_add": 10, "frame_base_ms": 16, "frame_load_add": 8,  "noise": 1.0,
     "outages": []},
    {"ip": "192.168.1.102", "battery_start": 80,  "drain_rate": 5.5, "charge_hour": 10, "charge_rate": 25,
     "temp_base": 34, "temp_load_add": 12, "frame_base_ms": 18, "frame_load_add": 10, "noise": 1.2,
     "outages": [(3.0, 3.5)]},
    {"ip": "192.168.1.103", "battery_start": 100, "drain_rate": 3.0, "charge_hour": 14, "charge_rate": 18,
     "temp_base": 29, "temp_load_add": 8,  "frame_base_ms": 14, "frame_load_add": 6,  "noise": 0.8,
     "outages": []},
    {"ip": "192.168.1.104", "battery_start": 60,  "drain_rate": 6.0, "charge_hour": 8,  "charge_rate": 30,
     "temp_base": 36, "temp_load_add": 14, "frame_base_ms": 22, "frame_load_add": 12, "noise": 1.5,
     "outages": [(13.0, 14.0)]},
    {"ip": "192.168.1.105", "battery_start": 90,  "drain_rate": 4.5, "charge_hour": 11, "charge_rate": 22,
     "temp_base": 33, "temp_load_add": 9,  "frame_base_ms": 17, "frame_load_add": 7,  "noise": 1.0,
     "outages": [(6.0, 6.5), (18.0, 18.5)]},
    {"ip": "192.168.1.106", "battery_start": 75,  "drain_rate": 7.0, "charge_hour": 9,  "charge_rate": 35,
     "temp_base": 38, "temp_load_add": 16, "frame_base_ms": 25, "frame_load_add": 15, "noise": 2.0,
     "outages": []},
    {"ip": "192.168.1.107", "battery_start": 100, "drain_rate": 2.5, "charge_hour": 16, "charge_rate": 15,
     "temp_base": 28, "temp_load_add": 7,  "frame_base_ms": 13, "frame_load_add": 5,  "noise": 0.7,
     "outages": [(22.0, 23.5)]},
    {"ip": "192.168.1.108", "battery_start": 50,  "drain_rate": 5.0, "charge_hour": 7,  "charge_rate": 28,
     "temp_base": 35, "temp_load_add": 11, "frame_base_ms": 20, "frame_load_add": 9,  "noise": 1.3,
     "outages": [(10.5, 11.0), (15.5, 16.0)]},
    {"ip": "192.168.1.109", "battery_start": 85,  "drain_rate": 4.8, "charge_hour": 13, "charge_rate": 24,
     "temp_base": 32, "temp_load_add": 13, "frame_base_ms": 19, "frame_load_add": 11, "noise": 1.1,
     "outages": []},
    {"ip": "192.168.1.110", "battery_start": 70,  "drain_rate": 8.0, "charge_hour": 6,  "charge_rate": 40,
     "temp_base": 40, "temp_load_add": 18, "frame_base_ms": 28, "frame_load_add": 18, "noise": 2.5,
     "outages": [(1.0, 2.0), (20.0, 21.0)]},
]

HEADERS   = {"Authorization": f"Token {TOKEN}", "Content-Type": "text/plain; charset=utf-8"}
WRITE_URL = f"{INFLUX_HOST}/api/v2/write?org={ORG}&bucket={BUCKET}&precision=ns"

def write_lines(lines):
    body = "\n".join(lines).encode()
    req  = urllib.request.Request(WRITE_URL, data=body, headers=HEADERS, method="POST")
    try:
        with urllib.request.urlopen(req, timeout=10) as r:
            return r.status
    except urllib.error.HTTPError as e:
        return e.code

def battery_at(hour, d):
    ch_end   = d["charge_hour"] + min(3.0,
        (100 - (d["battery_start"] - d["drain_rate"] * d["charge_hour"])) / d["charge_rate"])
    lvl_ch   = d["battery_start"] - d["drain_rate"] * d["charge_hour"]
    if hour < d["charge_hour"]:
        v = d["battery_start"] - d["drain_rate"] * hour
    elif hour < ch_end:
        v = lvl_ch + d["charge_rate"] * (hour - d["charge_hour"])
    else:
        v = min(100, lvl_ch + d["charge_rate"] * (ch_end - d["charge_hour"])) \
            - d["drain_rate"] * (hour - ch_end)
    return max(3, min(100, v))

def metrics(d, hour, rng):
    batt  = int(round(max(1, min(100,
        battery_at(hour, d) + rng.gauss(0, 1.2 * d["noise"])))))
    temp  = d["temp_base"] + 5.0 * math.sin(math.pi * hour / 14)
    if 9 <= hour <= 15:
        temp += d["temp_load_add"]
    temp  = max(20.0, min(75.0, temp + rng.gauss(0, 1.0 * d["noise"])))
    frame = d["frame_base_ms"] + 8.0 * math.sin(math.pi * hour / 12)
    if 9 <= hour <= 15:
        frame += d["frame_load_add"]
    frame += rng.gauss(0, 2.0 * d["noise"])
    if rng.random() < 0.04:
        frame += rng.uniform(30, 80)
    return batt, temp, max(5.0, frame)

rngs       = [random.Random(i * 999) for i in range(len(DEVICES))]
total_ticks = DURATION_HOURS * 60
t_end       = time.time() + DURATION_HOURS * 3600
tick        = 0

end_str = (datetime.datetime.now() + datetime.timedelta(hours=DURATION_HOURS)).strftime("%H:%M")
print(f"Streaming live data every {INTERVAL_S}s for {DURATION_HOURS}h (until {end_str}).")
print("Press Ctrl+C to stop.\n")

while time.time() < t_end:
    loop_start = time.time()
    ts_ns      = int(loop_start * 1_000_000_000)
    now_dt     = datetime.datetime.now()
    hour       = now_dt.hour + now_dt.minute / 60.0 + now_dt.second / 3600.0

    lines = []
    for idx, d in enumerate(DEVICES):
        if not any(s <= hour < e for s, e in d["outages"]):
            batt, temp, frame = metrics(d, hour, rngs[idx])
            lines += [
                f"system,device={d['ip']} battery_pct={batt}i,temperature_c={temp:.3f} {ts_ns}",
                f"frame,device={d['ip']} processing_ms={frame:.3f} {ts_ns}",
            ]

    status  = write_lines(lines)
    tick   += 1
    elapsed = time.time() - loop_start
    remaining_h = (t_end - time.time()) / 3600
    print(f"  tick {tick:4d}/{total_ticks}  {remaining_h:.2f}h left"
          f"  devices={len(lines)//2}  HTTP {status}   ", end="\r", flush=True)

    time.sleep(max(0.0, INTERVAL_S - elapsed))

print(f"\nDone — {tick} ticks written.")

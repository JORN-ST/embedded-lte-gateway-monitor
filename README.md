
# Embedded LTE Gateway Monitor v2.0

Lightweight Linux daemon for LTE signal monitoring - built by Andre, Senior Embedded Engineer (14y exp, comeback 2026).

![C++20](https://img.shields.io/badge/C%2B%2B-20-blue)
![Linux](https://img.shields.io/badge/Linux-daemon-green)
![API](https://img.shields.io/badge/API-REST-orange)

### Architecture
- **Writer thread** -> creates `/tmp/lte_signal.txt` (simulates AT modem)
- **Reader thread** -> parses file (file-based IPC pattern)
- **HTTP Server** -> serves WebUI + JSON API on :8080

### Demo
`GET /api/signal` returns:
```json
{"rssi":-78,"rsrp":-92,"rsrq":-11,"quality":"GOOD"}
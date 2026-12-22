// test-rpi-bh1750.cpp
//
// Loads the driver through the VSCP Level II driver API (VSCPOpen, VSCPRead,
// VSCPClose) with simulated BH1750 sensors and checks the measurement
// events: class, coding, sensor index, zone and subzone, the automatic and
// fixed range (modes and MTreg), the interval, the address, autodetection and
// the error event of a sensor that does not answer.
//
// Usage: test-rpi-bh1750 <path to the driver shared library>
//
// This file is part of the VSCP (https://www.vscp.org)
//
// The MIT License (MIT)
//
// Copyright © 2000-2026 Ake Hedman and contributors, the VSCP Project
// <info@vscp.org>
//

#include <dlfcn.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <chrono>
#include <string>
#include <vector>

#include <vscp.h>
#include <vscp-class.h>
#include <vscp-type.h>

// The driver API
typedef long (*fnOpen)(const char *, const char *);
typedef int (*fnClose)(long);
typedef int (*fnRead)(long, vscpEvent *, unsigned long);
typedef unsigned long (*fnGetVersion)(void);

static fnOpen pOpen;
static fnClose pClose;
static fnRead pRead;
static fnGetVersion pGetVersion;

static int g_failed = 0;
static int g_passed = 0;

// The driver's GUID
static const uint8_t g_guid[16] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFC,
                                    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x00, 0x02 };

struct event_t {
  uint16_t vscp_class;
  uint16_t vscp_type;
  std::vector<uint8_t> data;
  uint8_t guid[16];
};

static void
check(bool ok, const std::string &what)
{
  if (ok) {
    g_passed++;
    printf("PASS: %s\n", what.c_str());
  }
  else {
    g_failed++;
    printf("FAIL: %s\n", what.c_str());
  }
}

// The driver configuration: no autodetection on the real I2C buses, a
// short interval, no logging
static std::string
config(const std::string &extra)
{
  return std::string("{ \"interval\" : 1, \"autodetect\" : false, ") + extra +
         ", \"logging\" : { \"console-enable-log\" : false, \"file-enable-log\" : false } }";
}

// Read one event from the driver. Returns false on timeout.
static bool
receive(long h, event_t &e, unsigned long timeout = 3000)
{
  vscpEvent ev;
  memset(&ev, 0, sizeof(ev));
  if (0 != pRead(h, &ev, timeout)) {
    return false;
  }
  e.vscp_class = ev.vscp_class;
  e.vscp_type  = ev.vscp_type;
  e.data.assign(ev.pdata, ev.pdata + ev.sizeData);
  memcpy(e.guid, ev.GUID, 16);
  delete[] ev.pdata;
  return true;
}

// Big endian (MSB first) float and double
static double
getFloat(const uint8_t *p)
{
  uint32_t u = ((uint32_t) p[0] << 24) | ((uint32_t) p[1] << 16) | ((uint32_t) p[2] << 8) | p[3];
  float f;
  memcpy(&f, &u, 4);
  return f;
}

static double
getDouble(const uint8_t *p)
{
  uint64_t u = 0;
  for (int i = 0; i < 8; i++) {
    u = (u << 8) | p[i];
  }
  double d;
  memcpy(&d, &u, 8);
  return d;
}

static bool
near(double a, double b, double rel = 0.005)
{
  return fabs(a - b) <= rel * fabs(b) + 1e-9;
}

// Open the driver, take its first event, close it
static bool
firstEvent(const std::string &cfg, event_t &e)
{
  long h = pOpen(config(cfg).c_str(), (const char *) g_guid);
  if (0 == h) {
    return false;
  }
  bool ok = receive(h, e);
  pClose(h);
  return ok;
}

int
main(int argc, char *argv[])
{
  // Unbuffered: if the test is stopped, what it printed is not lost
  setvbuf(stdout, NULL, _IONBF, 0);

  if (argc < 2) {
    fprintf(stderr, "Usage: %s <path to the driver>\n", argv[0]);
    return 2;
  }

  void *lib = dlopen(argv[1], RTLD_NOW);
  if (NULL == lib) {
    fprintf(stderr, "Failed to load %s: %s\n", argv[1], dlerror());
    return 2;
  }

  pOpen       = (fnOpen) dlsym(lib, "VSCPOpen");
  pClose      = (fnClose) dlsym(lib, "VSCPClose");
  pRead       = (fnRead) dlsym(lib, "VSCPRead");
  pGetVersion = (fnGetVersion) dlsym(lib, "VSCPGetVersion");
  if (!pOpen || !pClose || !pRead || !pGetVersion) {
    fprintf(stderr, "The driver does not have the Level II driver API\n");
    return 2;
  }
  printf("Driver version 0x%08lX\n", pGetVersion());

  event_t e;
  const char *s250 =
    "\"sensors\" : [ { \"device\" : \"simulate:250\", \"index\" : 3, \"zone\" : 4, \"subzone\" : 5 } ]";

  // ---- CLASS1.MEASUREMENT illuminance, float coding ----

  bool ok = firstEvent(s250, e);
  check(ok && (VSCP_CLASS1_MEASUREMENT == e.vscp_class) && (VSCP_TYPE_MEASUREMENT_ILLUMINANCE == e.vscp_type) &&
          (5 == e.data.size()) && (0xA0 == (e.data[0] & 0xE0)) && (0 == ((e.data[0] >> 3) & 3)) &&
          (3 == (e.data[0] & 7)) && near(getFloat(&e.data[1]), 250) && (0 == memcmp(e.guid, g_guid, 16)),
        "CLASS1.MEASUREMENT illuminance, float, lux, sensor index 3: 250");

  // ---- Other codings and classes ----

  ok = firstEvent(std::string(s250) + ", \"coding\" : \"string\"", e);
  check(ok && (VSCP_CLASS1_MEASUREMENT == e.vscp_class) && (0x40 == (e.data[0] & 0xE0)) &&
          near(atof(std::string(e.data.begin() + 1, e.data.end()).c_str()), 250),
        "CLASS1.MEASUREMENT, string coding: \"250\"");

  ok = firstEvent(std::string(s250) + ", \"coding\" : \"normalized\"", e);
  check(ok && (VSCP_CLASS1_MEASUREMENT == e.vscp_class) && (0x80 == (e.data[0] & 0xE0)) && (e.data.size() >= 3),
        "CLASS1.MEASUREMENT, normalized integer coding");

  ok = firstEvent(std::string(s250) + ", \"vscp-class\" : 1060", e);
  check(ok && (VSCP_CLASS2_MEASUREMENT_FLOAT == e.vscp_class) && (12 == e.data.size()) && (3 == e.data[0]) &&
          (4 == e.data[1]) && (5 == e.data[2]) && (0 == e.data[3]) && near(getDouble(&e.data[4]), 250),
        "CLASS2.MEASUREMENT_FLOAT: index 3, zone 4, subzone 5, lux, 250");

  ok = firstEvent(std::string(s250) + ", \"vscp-class\" : 1040", e);
  check(ok && (VSCP_CLASS2_MEASUREMENT_STR == e.vscp_class) && (3 == e.data[0]) && (4 == e.data[1]) &&
          (5 == e.data[2]) && (0 == e.data[3]) &&
          near(atof(std::string(e.data.begin() + 4, e.data.end()).c_str()), 250),
        "CLASS2.MEASUREMENT_STR: \"250\"");

  ok = firstEvent(std::string(s250) + ", \"vscp-class\" : 65", e);
  check(ok && (VSCP_CLASS1_MEASUREZONE == e.vscp_class) && (3 == e.data[0]) && (4 == e.data[1]) && (5 == e.data[2]) &&
          (e.data.size() >= 6),
        "CLASS1.MEASUREZONE: index 3, zone 4, subzone 5");

  ok = firstEvent(std::string(s250) + ", \"vscp-class\" : 70", e);
  check(ok && (VSCP_CLASS1_MEASUREMENT32 == e.vscp_class) && (4 == e.data.size()) && near(getFloat(&e.data[0]), 250),
        "CLASS1.MEASUREMENT32: 250");

  ok = firstEvent(std::string(s250) + ", \"vscp-class\" : 60", e);
  check(ok && (VSCP_CLASS1_MEASUREMENT64 == e.vscp_class) && (8 == e.data.size()) && near(getDouble(&e.data[0]), 250),
        "CLASS1.MEASUREMENT64: 250");

  ok = firstEvent("\"sensors\" : [ { \"device\" : \"simulate:250\", \"factor\" : 2, \"offset\" : 10 } ]", e);
  check(ok && near(getFloat(&e.data[1]), 510), "Factor 2, offset 10: 510");

  // ---- Automatic range ----

  ok = firstEvent("\"sensors\" : [ { \"device\" : \"simulate:10\" } ]", e);
  check(ok && near(getFloat(&e.data[1]), 10, 0.01), "Dark, 10 lx: high resolution mode 2 and MTreg 254 are picked");

  ok = firstEvent("\"sensors\" : [ { \"device\" : \"simulate:100000\" } ]", e);
  check(ok && near(getFloat(&e.data[1]), 100000), "Sunlight, 100000 lx: MTreg 31 is picked");

  ok = firstEvent("\"sensors\" : [ { \"device\" : \"simulate:20000\" } ], \"mode\" : \"high2\", \"mtreg\" : 254", e);
  check(ok && near(getFloat(&e.data[1]), 20000), "Start in mode high2, MTreg 254 with 20000 lx (full count): 20000");

  // ---- Fixed range ----

  ok = firstEvent("\"sensors\" : [ { \"device\" : \"simulate:100000\" } ], \"auto-range\" : false", e);
  check(ok && near(getFloat(&e.data[1]), 65535 / 1.2),
        "Fixed mode high, MTreg 69: 100000 lx gives a full count (54612 lx)");

  ok = firstEvent("\"sensors\" : [ { \"device\" : \"simulate:1000\" } ], \"auto-range\" : false, "
                  "\"mode\" : \"high2\", \"mtreg\" : 138",
                  e);
  check(ok && near(getFloat(&e.data[1]), 1000), "Fixed mode high2, MTreg 138: 1000");

  ok =
    firstEvent("\"sensors\" : [ { \"device\" : \"simulate:1000\" } ], \"auto-range\" : false, \"mode\" : \"low\"", e);
  check(ok && near(getFloat(&e.data[1]), 1000), "Fixed mode low: 1000");

  // ---- Logging ----

  {
    // A log file that cannot be opened must not stop the driver
    std::string cfg = "{ \"interval\" : 1, \"autodetect\" : false, " +
                      std::string("\"sensors\" : [ { \"device\" : \"simulate:20000\" } ]") +
                      ", \"logging\" : { \"console-enable-log\" : false, \"file-enable-log\" : true, "
                      "\"file-path\" : \"/does-not-exist/vscpl2drv-test.log\" } }";
    long h = pOpen(cfg.c_str(), (const char *) g_guid);
    check(0 != h, "A log file that cannot be opened: VSCPOpen still works");
    if (h) {
      event_t e;
      check(receive(h, e), "A log file that cannot be opened: readings are sent");
      pClose(h);
    }
  }

  // ---- Interval ----

  {
    long h = pOpen(config("\"sensors\" : [ { \"device\" : \"simulate:20000\" } ], \"interval\" : 1").c_str(),
                   (const char *) g_guid);
    check(0 != h, "VSCPOpen with interval 1 s");
    if (h) {
      receive(h, e);
      auto t0 = std::chrono::steady_clock::now();
      int n   = 0;
      for (int i = 0; i < 3; i++) {
        if (receive(h, e)) {
          n++;
        }
      }
      double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
      printf("      3 readings in %.2f s\n", s);
      check((3 == n) && (s > 2.7) && (s < 3.3), "Readings 1 s apart");
      pClose(h);
    }
  }

  // ---- Errors ----

  {
    // A configured sensor is used even if it does not answer (it may get
    // power later): it is reported with CLASS1.ERROR
    long h = pOpen(config("\"sensors\" : [ { \"device\" : \"simulate:none\", \"index\" : 6 } ]").c_str(),
                   (const char *) g_guid);
    check(0 != h, "VSCPOpen with a configured sensor that does not answer");
    if (h) {
      ok = receive(h, e);
      check(ok && (VSCP_CLASS1_ERROR == e.vscp_class) && (VSCP_TYPE_ERROR_HARDWARE == e.vscp_type) &&
              (3 == e.data.size()) && (6 == e.data[0]),
            "Sensor not answering: CLASS1.ERROR hardware error, index 6");
      check(!receive(h, e, 2500), "... reported once");
      pClose(h);
    }
  }

  {
    // A simulated sensor answers at 0x23 only
    long h = pOpen(
      config("\"sensors\" : [ { \"device\" : \"simulate:100\", \"address\" : \"0x5C\", \"index\" : 2 } ]").c_str(),
      (const char *) g_guid);
    if (h) {
      ok = receive(h, e);
      check(ok && (VSCP_CLASS1_ERROR == e.vscp_class) && (2 == e.data[0]),
            "Address \"0x5C\": the sensor is looked for there (nothing answers: CLASS1.ERROR)");
      pClose(h);
    }
    else {
      check(false, "VSCPOpen with address \"0x5C\"");
    }
  }

  check(0 == pOpen(std::string("{ \"autodetect\" : true, \"autodetect-devices\" : [ \"simulate:none\" ], "
                               "\"logging\" : { \"console-enable-log\" : false, \"file-enable-log\" : false } }")
                     .c_str(),
                   (const char *) g_guid),
        "Nothing configured and nothing found: VSCPOpen fails");

  check(0 == pOpen(config("\"sensors\" : [ { \"device\" : \"/dev/does-not-exist\" } ]").c_str(), (const char *) g_guid),
        "Missing I2C bus: VSCPOpen fails");

  // ---- Autodetection ----

  {
    std::string cfg = "\"sensors\" : [ { \"device\" : \"simulate:20\", \"index\" : 0 } ], \"autodetect\" : true, "
                      "\"autodetect-devices\" : [ \"simulate:none\", \"simulate:30\", \"simulate:20\" ]";
    // config() turns autodetection off, so the configuration is built here
    std::string full = std::string("{ \"interval\" : 1, ") + cfg +
                       ", \"logging\" : { \"console-enable-log\" : false, \"file-enable-log\" : false } }";
    long h = pOpen(full.c_str(), (const char *) g_guid);
    check(0 != h, "VSCPOpen with autodetection");
    if (h) {
      std::vector<std::pair<int, double>> seen;
      for (int i = 0; i < 4; i++) {
        if (receive(h, e)) {
          seen.push_back({ e.data[0] & 7, getFloat(&e.data[1]) });
        }
      }
      bool s0 = false, s1 = false, other = false;
      for (auto &p : seen) {
        if ((0 == p.first) && near(p.second, 20, 0.02)) {
          s0 = true;
        }
        else if ((1 == p.first) && near(p.second, 30, 0.02)) {
          s1 = true;
        }
        else {
          other = true;
        }
      }
      check(s0 && s1 && !other,
            "Configured sensor keeps index 0, the one found gets index 1, no sensor and the configured bus skipped");
      pClose(h);
    }
  }

  printf("\n%d passed, %d failed\n", g_passed, g_failed);
  return g_failed ? 1 : 0;
}

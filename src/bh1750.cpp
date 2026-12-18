// bh1750.cpp:
//
// This file is part of the VSCP (https://www.vscp.org)
//
// The MIT License (MIT)
//
// Copyright © 2000-2026 Ake Hedman and contributors, the VSCP Project
// <info@vscp.org>
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
//

#include <chrono>
#include <cmath>
#include <thread>

#include <stdlib.h>
#include <string.h>

#include "bh1750.h"

///////////////////////////////////////////////////////////////////////////////
// Constructor
//

CBh1750::CBh1750(void)
{
  m_address     = BH1750_ADDRESS_LOW;
  m_bOpen       = false;
  m_mt          = -1;
  m_bSimulate   = false;
  m_bSimPresent = false;
  m_simLux      = 0;
  m_simMt       = BH1750_MT_DEFAULT;
  m_simRaw      = 0;
}

///////////////////////////////////////////////////////////////////////////////
// Destructor
//

CBh1750::~CBh1750(void)
{
  close();
}

///////////////////////////////////////////////////////////////////////////////
// open
//

bool
CBh1750::open(const std::string &device, uint8_t address, std::string &errmsg)
{
  close();
  m_device  = device;
  m_address = address;
  m_mt      = -1;

  // Simulated sensor: "simulate:<lux>" (it answers at 0x23) or
  // "simulate:none" (no sensor: it does not answer)
  if (0 == device.rfind(BH1750_SIMULATE, 0)) {
    std::string what = device.substr(strlen(BH1750_SIMULATE));
    if ("none" == what) {
      m_bSimPresent = false;
    }
    else {
      char *pend = NULL;
      double lux = strtod(what.c_str(), &pend);
      if ((NULL == pend) || (0 != *pend) || (lux < 0) || (lux > 200000)) {
        errmsg = "'" + device + "' is not a simulated sensor (simulate:<0-200000> or simulate:none)";
        return false;
      }
      m_simLux      = lux;
      m_bSimPresent = (BH1750_ADDRESS_LOW == address);
    }
    m_simMt     = BH1750_MT_DEFAULT;
    m_simRaw    = 0;
    m_bSimulate = true;
    m_bOpen     = true;
    return true;
  }

  m_bSimulate = false;
  if (!m_i2c.open(device, address, errmsg)) {
    return false;
  }
  m_bOpen = true;
  return true;
}

///////////////////////////////////////////////////////////////////////////////
// close
//

void
CBh1750::close(void)
{
  if (m_bOpen) {
    command(BH1750_POWER_DOWN);
  }
  m_i2c.close();
  m_bOpen = false;
}

///////////////////////////////////////////////////////////////////////////////
// command
//

bool
CBh1750::command(uint8_t cmd)
{
  if (!m_bOpen) {
    return false;
  }

  if (m_bSimulate) {
    if (!m_bSimPresent) {
      return false;
    }
    if (BH1750_MT_HIGH == (cmd & 0xF8)) {
      m_simMt = static_cast<uint8_t>((m_simMt & 0x1F) | ((cmd & 0x07) << 5));
    }
    else if (BH1750_MT_LOW == (cmd & 0xE0)) {
      m_simMt = static_cast<uint8_t>((m_simMt & 0xE0) | (cmd & 0x1F));
    }
    else if ((cmd & 0xF0) == 0x10 || (cmd & 0xF0) == 0x20) {
      // A measurement: high resolution mode 2 counts twice as much
      double count = m_simLux * 1.2 * m_simMt / BH1750_MT_DEFAULT;
      if (BH1750_MODE_HIGH2 == (cmd & 0x03)) {
        count *= 2;
      }
      count    = std::floor(count);
      m_simRaw = (count > 65535) ? 65535 : static_cast<uint16_t>(count);
    }
    return true;
  }

  return m_i2c.write(&cmd, 1);
}

///////////////////////////////////////////////////////////////////////////////
// start
//

bool
CBh1750::start(uint8_t mode, uint8_t mt)
{
  if (mt != m_mt) {
    if (!command(static_cast<uint8_t>(BH1750_MT_HIGH | (mt >> 5))) ||
        !command(static_cast<uint8_t>(BH1750_MT_LOW | (mt & 0x1F)))) {
      m_mt = -1;
      return false;
    }
    m_mt = mt;
  }
  if (!command(static_cast<uint8_t>(BH1750_ONE_TIME + mode))) {
    // The sensor may have lost power and the measurement time register with
    // it: it is sent again with the next measurement
    m_mt = -1;
    return false;
  }
  return true;
}

///////////////////////////////////////////////////////////////////////////////
// readRaw
//

bool
CBh1750::readRaw(uint16_t &raw)
{
  if (!m_bOpen) {
    return false;
  }

  if (m_bSimulate) {
    if (!m_bSimPresent) {
      return false;
    }
    raw = m_simRaw;
    return true;
  }

  uint8_t buf[2] = { 0, 0 };
  if (!m_i2c.read(buf, 2)) {
    m_mt = -1;
    return false;
  }
  raw = static_cast<uint16_t>((buf[0] << 8) | buf[1]);
  return true;
}

///////////////////////////////////////////////////////////////////////////////
// probe
//

bool
CBh1750::probe(void)
{
  if (!command(BH1750_POWER_ON) || !start(BH1750_MODE_LOW, BH1750_MT_DEFAULT)) {
    return false;
  }
  if (!m_bSimulate) {
    std::this_thread::sleep_for(std::chrono::milliseconds(measurementTime(BH1750_MODE_LOW, BH1750_MT_DEFAULT)));
  }
  uint16_t raw = 0;
  bool ok      = readRaw(raw);
  command(BH1750_POWER_DOWN);
  return ok;
}

///////////////////////////////////////////////////////////////////////////////
// resolution
//

double
CBh1750::resolution(uint8_t mode, uint8_t mt)
{
  double res = (1.0 / 1.2) * BH1750_MT_DEFAULT / mt;
  if (BH1750_MODE_HIGH2 == mode) {
    res /= 2;
  }
  return res;
}

///////////////////////////////////////////////////////////////////////////////
// measurementTime
//

int
CBh1750::measurementTime(uint8_t mode, uint8_t mt)
{
  int base = (BH1750_MODE_LOW == mode) ? 24 : 180;
  return (base * mt + BH1750_MT_DEFAULT - 1) / BH1750_MT_DEFAULT + 10;
}

///////////////////////////////////////////////////////////////////////////////
// modeName
//

const char *
CBh1750::modeName(uint8_t mode)
{
  switch (mode) {
    case BH1750_MODE_HIGH2:
      return "high2";
    case BH1750_MODE_LOW:
      return "low";
    default:
      return "high";
  }
}

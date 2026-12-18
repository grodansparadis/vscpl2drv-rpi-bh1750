// bh1750.h:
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
// ----------------------------------------------------------------------------
//  One ROHM BH1750 (BH1750FVI) ambient light sensor on a Linux I2C bus. Also
//  a simulated sensor for tests ("simulate:<lux>", "simulate:none"), which
//  takes the chip's commands, so modes and MTreg work as on the chip.
//
//  The BH1750 has no registers, only one-byte commands:
//    0x00 power down, 0x01 power on, 0x07 reset
//    0x10/0x11/0x13 continuous high resolution / high resolution 2 / low
//      resolution measurement
//    0x20/0x21/0x23 one-time measurement in the same modes (the chip powers
//      down when it is done)
//    0x40 | MT[7:5], 0x60 | MT[4:0]  measurement time register (31-254,
//      default 69)
//  A read gives the count, two bytes MSB first. lux = count / 1.2 * 69 / MT,
//  and half of that in high resolution mode 2. A measurement takes at most
//  180 ms * MT / 69 (high resolution modes) or 24 ms * MT / 69 (low).
// ----------------------------------------------------------------------------

#if !defined(VSCP_BH1750_H__INCLUDED_)
#define VSCP_BH1750_H__INCLUDED_

#include <stdint.h>
#include <string>

#include "i2c.h"

// Device name prefix of simulated sensors
#define BH1750_SIMULATE "simulate:"

// The I2C addresses of the BH1750 (ADDR pin low and high)
#define BH1750_ADDRESS_LOW  0x23
#define BH1750_ADDRESS_HIGH 0x5C

// Commands
#define BH1750_POWER_DOWN 0x00
#define BH1750_POWER_ON   0x01
#define BH1750_RESET      0x07
#define BH1750_ONE_TIME   0x20 // + mode
#define BH1750_MT_HIGH    0x40 // | MT[7:5]
#define BH1750_MT_LOW     0x60 // | MT[4:0]

// Measurement modes (added to the one-time command)
#define BH1750_MODE_HIGH  0x00 // 1 lx resolution (at MT 69)
#define BH1750_MODE_HIGH2 0x01 // 0.5 lx resolution (at MT 69)
#define BH1750_MODE_LOW   0x03 // 4 lx resolution (at MT 69)

// Measurement time register
#define BH1750_MT_DEFAULT 69
#define BH1750_MT_MIN     31
#define BH1750_MT_MAX     254

///////////////////////////////////////////////////////////////////////////////
// CBh1750
//

class CBh1750 {

public:
  CBh1750(void);
  ~CBh1750(void);

  /*!
    @brief Open the sensor
    @param device The I2C bus, /dev/i2c-N, or a simulated sensor (it answers
      at address 0x23)
    @param address The I2C address (0x23 or 0x5C)
    @param errmsg Set to a description of the problem if the open fails
    @return true on success
  */
  bool open(const std::string &device, uint8_t address, std::string &errmsg);

  /*!
    @brief Close the sensor (it is powered down first)
  */
  void close(void);

  /*!
    @brief Check if the sensor is open
  */
  bool isOpen(void) const { return m_bOpen; }

  /*!
    @brief Send a command
    @return true if the sensor took it
  */
  bool command(uint8_t cmd);

  /*!
    @brief Start a one-time measurement
    @param mode BH1750_MODE_HIGH, _HIGH2 or _LOW
    @param mt Measurement time register (31-254)
    @return true if the sensor took the commands
  */
  bool start(uint8_t mode, uint8_t mt);

  /*!
    @brief Read the count of the last measurement
    @return true on success
  */
  bool readRaw(uint16_t &raw);

  /*!
    @brief Check that a BH1750 answers: it takes the power on command, makes a
      low resolution measurement and gives its count
    @return true if it does
  */
  bool probe(void);

  /*!
    @brief lux per count in a mode with a measurement time register
  */
  static double resolution(uint8_t mode, uint8_t mt);

  /*!
    @brief The longest time a measurement takes, in ms
  */
  static int measurementTime(uint8_t mode, uint8_t mt);

  /*!
    @brief The name of a mode (high, high2, low)
  */
  static const char *modeName(uint8_t mode);

  /*!
    @brief The device name (bus or simulated sensor)
  */
  const std::string &getDevice(void) const { return m_device; }

  /*!
    @brief The I2C address
  */
  uint8_t getAddress(void) const { return m_address; }

private:
  std::string m_device; // Device name
  uint8_t m_address;    // I2C address
  CI2c m_i2c;           // The bus
  bool m_bOpen;         // True when open
  int m_mt;             // Measurement time register sent last (-1: not sent)
  bool m_bSimulate;     // Simulated sensor
  bool m_bSimPresent;   // A simulated sensor answers
  double m_simLux;      // Light on a simulated sensor
  uint8_t m_simMt;      // Measurement time register of a simulated sensor
  uint16_t m_simRaw;    // Count of a simulated sensor
};

#endif // !defined(VSCP_BH1750_H__INCLUDED_)

// i2c.h:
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
//  One device on a Linux I2C bus (/dev/i2c-N), through the kernel's i2c-dev
//  interface. No library and no root rights are needed, only access to the
//  bus device (the i2c group on Raspberry Pi OS).
// ----------------------------------------------------------------------------

#if !defined(VSCP_I2C_H__INCLUDED_)
#define VSCP_I2C_H__INCLUDED_

#include <stddef.h>
#include <stdint.h>
#include <string>
#include <vector>

///////////////////////////////////////////////////////////////////////////////
// CI2c
//

class CI2c {

public:
  CI2c(void);
  ~CI2c(void);

  /*!
    @brief Open a bus and select the device on it
    @param bus The bus device, /dev/i2c-N
    @param address The 7-bit address of the device
    @param errmsg Set to a description of the problem if the open fails
    @return true on success
  */
  bool open(const std::string &bus, uint8_t address, std::string &errmsg);

  /*!
    @brief Close the bus
  */
  void close(void);

  /*!
    @brief Check if the bus is open
  */
  bool isOpen(void) const { return m_fd >= 0; }

  /*!
    @brief Write bytes to the device (one I2C write)
    @return true if the device took all of them
  */
  bool write(const uint8_t *pbuf, size_t len);

  /*!
    @brief Read bytes from the device (one I2C read)
    @return true if all were read
  */
  bool read(uint8_t *pbuf, size_t len);

  /*!
    @brief Write, then read after a repeated start, in one transfer (as a
      register read needs)
    @return true on success
  */
  bool writeRead(const uint8_t *pwr, size_t wrlen, uint8_t *prd, size_t rdlen);

  /*!
    @brief The bus device
  */
  const std::string &getBus(void) const { return m_bus; }

  /*!
    @brief The device address
  */
  uint8_t getAddress(void) const { return m_address; }

  /*!
    @brief The I2C buses of the computer, /dev/i2c-N in number order
  */
  static std::vector<std::string> listBuses(void);

private:
  std::string m_bus; // Bus device
  uint8_t m_address; // 7-bit device address
  int m_fd;          // i2c-dev file descriptor
};

#endif // !defined(VSCP_I2C_H__INCLUDED_)

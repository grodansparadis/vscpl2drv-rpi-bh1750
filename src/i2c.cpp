// i2c.cpp:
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

#include <algorithm>

#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <linux/i2c-dev.h>
#include <linux/i2c.h>

#include "i2c.h"

///////////////////////////////////////////////////////////////////////////////
// Constructor
//

CI2c::CI2c(void)
{
  m_address = 0;
  m_fd      = -1;
}

///////////////////////////////////////////////////////////////////////////////
// Destructor
//

CI2c::~CI2c(void)
{
  close();
}

///////////////////////////////////////////////////////////////////////////////
// open
//

bool
CI2c::open(const std::string &bus, uint8_t address, std::string &errmsg)
{
  close();
  m_bus     = bus;
  m_address = address;

  if (address > 0x7F) {
    errmsg = "Invalid I2C address";
    return false;
  }

  m_fd = ::open(bus.c_str(), O_RDWR);
  if (m_fd < 0) {
    errmsg = "Failed to open " + bus + ": " + strerror(errno);
    if (EACCES == errno) {
      errmsg += " (add the user to the group that owns the device, normally i2c)";
    }
    return false;
  }

  if (ioctl(m_fd, I2C_SLAVE, static_cast<unsigned long>(address)) < 0) {
    int err = errno;
    char buf[8];
    snprintf(buf, sizeof(buf), "0x%02X", address);
    errmsg = "Failed to select address " + std::string(buf) + " on " + bus + ": " + strerror(err);
    if (EBUSY == err) {
      errmsg += " (a kernel driver uses the address: remove the dtoverlay that loads it)";
    }
    ::close(m_fd);
    m_fd = -1;
    return false;
  }

  return true;
}

///////////////////////////////////////////////////////////////////////////////
// close
//

void
CI2c::close(void)
{
  if (m_fd >= 0) {
    ::close(m_fd);
  }
  m_fd = -1;
}

///////////////////////////////////////////////////////////////////////////////
// write
//

bool
CI2c::write(const uint8_t *pbuf, size_t len)
{
  if (m_fd < 0) {
    return false;
  }
  return ::write(m_fd, pbuf, len) == static_cast<ssize_t>(len);
}

///////////////////////////////////////////////////////////////////////////////
// read
//

bool
CI2c::read(uint8_t *pbuf, size_t len)
{
  if (m_fd < 0) {
    return false;
  }
  return ::read(m_fd, pbuf, len) == static_cast<ssize_t>(len);
}

///////////////////////////////////////////////////////////////////////////////
// writeRead
//

bool
CI2c::writeRead(const uint8_t *pwr, size_t wrlen, uint8_t *prd, size_t rdlen)
{
  if (m_fd < 0) {
    return false;
  }

  struct i2c_msg msgs[2];
  msgs[0].addr  = m_address;
  msgs[0].flags = 0;
  msgs[0].len   = static_cast<__u16>(wrlen);
  msgs[0].buf   = const_cast<uint8_t *>(pwr);
  msgs[1].addr  = m_address;
  msgs[1].flags = I2C_M_RD;
  msgs[1].len   = static_cast<__u16>(rdlen);
  msgs[1].buf   = prd;

  struct i2c_rdwr_ioctl_data data;
  data.msgs  = msgs;
  data.nmsgs = 2;

  return ioctl(m_fd, I2C_RDWR, &data) == 2;
}

///////////////////////////////////////////////////////////////////////////////
// listBuses
//

std::vector<std::string>
CI2c::listBuses(void)
{
  std::vector<std::string> buses;
  glob_t g;
  if (0 == glob("/dev/i2c-*", 0, NULL, &g)) {
    for (size_t i = 0; i < g.gl_pathc; i++) {
      buses.push_back(g.gl_pathv[i]);
    }
  }
  globfree(&g);

  // Number order: /dev/i2c-2 before /dev/i2c-10
  std::sort(buses.begin(), buses.end(), [](const std::string &a, const std::string &b) {
    return atoi(a.c_str() + 9) < atoi(b.c_str() + 9);
  });
  return buses;
}

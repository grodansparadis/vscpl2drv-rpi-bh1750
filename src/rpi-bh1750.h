// rpi-bh1750.h:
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
//  The main driver class of the BH1750 driver. It finds BH1750 ambient light
//  sensors on the I2C buses (or uses the configured ones), makes a one-time
//  measurement in each at the configured interval with the mode and
//  measurement time that fit the light, and sends the illuminance in lux as
//  VSCP measurement events.
// ----------------------------------------------------------------------------

#if !defined(VSCP_RPI_BH1750_DRV_H__INCLUDED_)
#define VSCP_RPI_BH1750_DRV_H__INCLUDED_

#include <chrono>
#include <list>
#include <vector>
#include <string>

#include <pthread.h>
#include <stdio.h>
#include <string.h>

#include <semaphore.h>
#include <syslog.h>
#include <unistd.h>

#include <time.h>

#include <guid.h>
#include <vscp.h>

#include <nlohmann/json.hpp> // Needs C++11  -std=c++11

#include "spdlog/sinks/rotating_file_sink.h"
#include "spdlog/spdlog.h"

#include "bh1750.h"

// https://github.com/nlohmann/json
using json = nlohmann::json;

// Maximum number of events in the send queue
const uint16_t MAX_ITEMS_IN_QUEUE = 32000;

#define DRIVER_COPYRIGHT "Copyright © 2000-2026 Ake Hedman, the VSCP Project, https://www.vscp.org"

// Data coding of CLASS1.MEASUREMENT events
enum class measurementCoding { FLOAT, STRING, NORMALIZED };

// The automatic range uses the most sensitive setting that gives at most
// this count
#define BH1750_RANGE_HIGH 50000

// Most changes of mode and measurement time for one reading
#define BH1750_MAX_RANGE_CHANGES 4

// Least interval between readings (seconds): a measurement in the dark
// takes 0.67 s
#define BH1750_MIN_INTERVAL 1.0

///////////////////////////////////////////////////////////////////////////////
// sensor_t
//
// One BH1750: where it is, where its events go and its state
//

struct sensor_t {
  std::string device;                            // I2C bus, /dev/i2c-N
  uint8_t address;                               // I2C address
  std::string name;                              // Name in the log
  uint8_t index;                                 // Sensor index of its events
  uint8_t zone;                                  // Zone of its events
  uint8_t subzone;                               // Subzone of its events
  double factor;                                 // The reading is multiplied by this
  double offset;                                 // and this is added (lux)
  bool bAutodetected;                            // Found by autodetection
  bool bLostReported;                            // Sensor not answering reported
  bool bOverReported;                            // Too much light reported
  uint8_t mode;                                  // Measurement mode in use
  uint8_t mt;                                    // Measurement time register in use
  bool bDue;                                     // A reading is due
  bool bMeasuring;                               // A measurement has been started
  int changes;                                   // Range changes made for this reading
  std::chrono::steady_clock::time_point readyAt; // When the measurement is done
  CBh1750 *psensor;                              // The sensor
};

///////////////////////////////////////////////////////////////////////////////
// CBh1750Drv
//
// The main driver class. The VSCP driver API (see vscpl2drv-rpi-bh1750.cpp)
// forwards all calls to an instance of this class.
//

class CBh1750Drv {

public:
  CBh1750Drv(void);
  ~CBh1750Drv(void);

  /*!
    @brief Init and start the driver
    @param path Path to configuration file (or JSON configuration string)
    @param pguid Pointer to GUID for the driver
    @return VSCP_ERROR_SUCCESS if all is OK, otherwise VSCP error code.
  */
  int open(std::string &path, const uint8_t *pguid);

  /*!
    @brief Close the driver
    @return VSCP_ERROR_SUCCESS if all is OK, otherwise VSCP error code.
  */
  int close(void);

  /*!
    @brief Load configuration from file or JSON string
    @param path Path to configuration file or a JSON configuration string
    @return VSCP_ERROR_SUCCESS if all is OK, otherwise VSCP error code.
            VSCP_ERROR_PARSING if there is a parsing error.
  */
  int doLoadConfig(std::string &path);

  /*!
    @brief Save configuration to file
    @return VSCP_ERROR_SUCCESS if all is OK, otherwise VSCP error code.
  */
  int doSaveConfig(void);

  /*!
    @brief Start the driver worker thread
    @return VSCP_ERROR_SUCCESS if all is OK, otherwise VSCP error code.
  */
  int start(void);

  /*!
    @brief Stop the driver worker thread
    @return VSCP_ERROR_SUCCESS if all is OK, otherwise VSCP error code.
  */
  int stop(void);

  /*!
    @brief Restart the driver worker thread
    @return VSCP_ERROR_SUCCESS if all is OK, otherwise VSCP error code.
  */
  int restart(void);

  /*!
    @brief Add an event to the send queue (host --> driver --> device)

    Events written to the driver by the host application (for example the
    VSCP daemon) end up here. The worker thread picks them up and should
    deliver them to the device/service this driver interfaces.

    @param pEvent Pointer to the VSCP event. The driver takes over ownership
      of the event and will free it when it has been handled.
    @return VSCP_ERROR_SUCCESS on success, otherwise VSCP error code.
  */
  int addEvent2SendQueue(const vscpEvent *pEvent);

  /*!
    @brief Add an event to the receive queue (device --> driver --> host)

    Call this method when the device/service this driver interfaces has
    produced data that should be sent as a VSCP event to the host
    application.

    @param pEvent Pointer to the VSCP event. The driver takes over ownership
      of the event and will free it when it has been handled.
    @return VSCP_ERROR_SUCCESS on success, otherwise VSCP error code.
  */
  int addEvent2ReceiveQueue(const vscpEvent *pEvent);

  /*!
    @brief Add an event ex to the receive queue (device --> driver --> host)
    @param ex Reference to the VSCP event ex
    @return VSCP_ERROR_SUCCESS on success, otherwise VSCP error code.
  */
  int addEvent2ReceiveQueue(vscpEventEx &ex);

  /*!
    @brief Open the configured sensors and find the others
    @return Number of sensors that are used
  */
  size_t openSensors(void);

  /*!
    @brief Close all sensors
  */
  void closeSensors(void);

  /*!
    @brief Work on a sensor: start a measurement, or read the one that is
      done and change the range if the count does not fit, otherwise send
      its measurement event
    @param sensor The sensor
  */
  void readSensor(sensor_t &sensor);

  /*!
    @brief The mode and measurement time that fit a count
    @param raw The count read with mode and mt
    @param mode Mode, changed to the one to use
    @param mt Measurement time register, changed to the one to use
    @return true if they were changed
  */
  static bool chooseRange(uint16_t raw, uint8_t &mode, uint8_t &mt);

  /*!
    @brief Lux from a count
    @param raw The count
    @param mode Mode it was read in
    @param mt Measurement time register it was read with
    @return The illuminance in lux
  */
  static double toLux(uint16_t raw, uint8_t mode, uint8_t mt);

  /*!
    @brief Make the measurement event of an illuminance
    @param ex Event to fill in (GUID, class, type, data)
    @param sensor The sensor
    @param lux Illuminance in lux
    @return true on success
  */
  bool makeMeasurementEvent(vscpEventEx &ex, const sensor_t &sensor, double lux);

  /*!
    @brief Send CLASS1.ERROR for a sensor (sensor lost)
    @param sensor The sensor
    @param type Error type
  */
  void sendSensorError(const sensor_t &sensor, uint16_t type);

  /*!
    @brief Called by the worker thread when it starts
  */
  void workerStarted(void);

  /*!
    @brief Act on an event from the host (it has passed the rx-filter)
    @param pEvent The event
  */
  void handleHostEvent(const vscpEvent *pEvent);

  /*!
    @brief Periodic work, called by the worker thread between events
  */
  void poll(void);

public:
  /// Parsed Config file
  json m_j_config;

  // ------------------------------------------------------------------------

  // * * * Configuration

  /// Path to configuration file
  std::string m_path;

  /// True if config is remote writable
  bool m_bWriteEnable;

  /// Filters events we are not interested in
  vscpEventFilter m_rxfilter;

  /////////////////////////////////////////////////////////
  //                   Light sensors
  /////////////////////////////////////////////////////////

  double m_interval;                                // Seconds between readings
  uint16_t m_vscpClass;                             // Class of the measurement events
  measurementCoding m_coding;                       // Data coding (CLASS1.MEASUREMENT)
  uint8_t m_index;                                  // First sensor index for found sensors
  uint8_t m_zone;                                   // Zone for found sensors
  uint8_t m_subzone;                                // Subzone for found sensors
  bool m_bAutoRange;                                // Pick mode and measurement time by the light
  uint8_t m_mode;                                   // Mode (first one with auto-range)
  uint8_t m_mt;                                     // Measurement time register (first one with auto-range)
  bool m_bAutodetect;                               // Look for sensors on the I2C buses
  std::vector<std::string> m_autodetectDevices;     // Buses to look at (empty: /dev/i2c-*)
  bool m_bReportErrors;                             // Send CLASS1.ERROR for lost sensors
  json m_j_sensors;                                 // Configured sensors
  std::vector<sensor_t> m_sensors;                  // The sensors in use
  std::chrono::steady_clock::time_point m_nextRead; // Time of the next reading

  /////////////////////////////////////////////////////////
  //                      Logging
  /////////////////////////////////////////////////////////

  bool m_bEnableFileLog;                       // True to enable logging
  spdlog::level::level_enum m_fileLogLevel;    // log level
  std::string m_fileLogPattern;                // log file pattern
  std::string m_path_to_log_file;              // Path to logfile
  uint32_t m_max_log_size;                     // Max size for logfile before rotating occurs
  uint16_t m_max_log_files;                    // Max log files to keep
  bool m_bConsoleLogEnable;                    // True to enable logging to console
  spdlog::level::level_enum m_consoleLogLevel; // log level
  std::string m_consoleLogPattern;             // Console log pattern

  // ------------------------------------------------------------------------

  bool m_bQuit;  // Flag to indicate that the worker thread should quit
  bool m_bDebug; // Debug flag (gives extra debug output)
  cguid m_guid;  // Driver GUID

  sem_t m_semReceiveQueue;               // Semaphore for receive queue
  pthread_mutex_t m_mutexReceiveQueue;   // Mutex for receive queue
  std::list<vscpEvent *> m_receiveQueue; // Receive queue

  sem_t m_semSendQueue;               // Semaphore for send queue
  pthread_mutex_t m_mutexSendQueue;   // Mutex for send queue
  std::list<vscpEvent *> m_sendQueue; // Send queue

  pthread_t m_workerThread; // Worker thread for the driver

private:
  uint16_t m_maxQueueSize; // Max size of send/receive queues
};

#endif // !defined(VSCP_RPI_BH1750_DRV_H__INCLUDED_)

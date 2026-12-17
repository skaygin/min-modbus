// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
#ifndef MINMODBUS_MODBUS_VERSION_H
#define MINMODBUS_MODBUS_VERSION_H

/**
 * @file ModbusVersion.h
 * @brief The library version, as numbers and as text. Included by MinModbus.h.
 *
 * Macros only: nothing is added to a sketch that does not use them.
 * The same version is in library.properties, library.json and the newest dated
 * heading of CHANGELOG.md; tools/check_version.py checks that they agree.
 */

/** Major version: a new one may break a sketch (see docs/VERSIONS.md). */
#define MINMODBUS_VERSION_MAJOR 0
/** Minor version. */
#define MINMODBUS_VERSION_MINOR 0
/** Patch version: fixes only. */
#define MINMODBUS_VERSION_PATCH 0
/** The version as text, e.g. for `Serial.println(F(MINMODBUS_VERSION));`. On AVR print it with `F()`, or the text is copied to RAM. */
#define MINMODBUS_VERSION "0.0.0"

#endif //MINMODBUS_MODBUS_VERSION_H

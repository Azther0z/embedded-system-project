#pragma once

#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

// Portable simulated data for the cloud-only milestone, not sensor readings.
static inline size_t formatSimulatedTelemetry(char *out, size_t capacity,
                                      uint32_t bootId, uint32_t sequence,
                                      uint64_t sampleUnixMs)
{
  if (out == NULL || capacity == 0U) return 0U;
  const int temperatures[] = {2500, 3100, 2800};
  const int temperature = temperatures[(sequence / 5U) % 3U];
  const unsigned int light = (sequence % 2U) ? 800U : 400U;
  const int length = snprintf(out, capacity,
      "{\"data\":{\"temperature_centi_c\":%d,\"light_raw\":%u,"
      "\"alarm\":%s,\"simulated\":true,\"boot_id\":\"%08" PRIx32
      "\",\"sequence\":%" PRIu32 ",\"sample_unix_ms\":%" PRIu64 "}}",
      temperature, light, temperature >= 3000 ? "true" : "false",
      bootId, sequence, sampleUnixMs);
  if (length < 0 || (size_t)length >= capacity)
  {
    out[0] = '\0';
    return 0U;
  }
  return (size_t)length;
}

// Forward a received STM32 sample. The timestamp belongs to its receipt,
// not to the later HTTP attempt. No field is synthesized by this function.
#include "uart_frame.h"
static inline size_t formatBridgeTelemetry(char *out, size_t capacity,
    const BridgeReading *reading, uint32_t bootId, uint64_t sampleUnixMs)
{
  if (!out || !capacity) return 0U;
  out[0] = '\0';
  if (!reading || reading->light_raw > 4095U || reading->alarm > 1U ||
      reading->simulated > 1U || !sampleUnixMs) return 0U;
  int length = snprintf(out, capacity,
      "{\"data\":{\"temperature_centi_c\":%d,\"light_raw\":%u,"
      "\"alarm\":%s,\"simulated\":%s,\"boot_id\":\"%08" PRIx32
      "\",\"sequence\":%" PRIu32 ",\"source_uptime_ms\":%" PRIu32
      ",\"sample_unix_ms\":%" PRIu64 "}}",
      (int)reading->temperature_centi_c, (unsigned int)reading->light_raw,
      reading->alarm ? "true" : "false", reading->simulated ? "true" : "false",
      bootId, reading->sequence, reading->uptime_ms, sampleUnixMs);
  if (length < 0 || (size_t)length >= capacity) { out[0] = '\0'; return 0U; }
  return (size_t)length;
}

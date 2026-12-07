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
      reading->simulated > 1U || reading->faults > 3U ||
      reading->raw_temperature > 1U || reading->temperature_raw > 4095U ||
      (reading->raw_temperature && reading->simulated) || reading->light_threshold > 4095U || reading->temperature_threshold > 4095U ||
      (!!reading->light_threshold != !!reading->temperature_threshold) ||
      (reading->light_threshold && !reading->raw_temperature) || reading->buzzer_test > 1U ||
      reading->buzzer_supported > 1U || !sampleUnixMs) return 0U;
  char temperature[8], light[6], raw[6], light_limit[6], temperature_limit[6], command[12];
  if (reading->split_thresholds_supported && reading->light_threshold) {
    snprintf(light_limit, sizeof(light_limit), "%u", (unsigned int)reading->light_threshold);
    snprintf(temperature_limit, sizeof(temperature_limit), "%u", (unsigned int)reading->temperature_threshold);
    snprintf(command, sizeof(command), "%" PRIu32, reading->command_id);
  } else {
    snprintf(light_limit, sizeof(light_limit), "null");
    snprintf(temperature_limit, sizeof(temperature_limit), "null");
    snprintf(command, sizeof(command), "null");
  }
  if (reading->raw_temperature && !(reading->faults & 1U))
    snprintf(raw, sizeof(raw), "%u", (unsigned int)reading->temperature_raw);
  else snprintf(raw, sizeof(raw), "null");
  if ((reading->faults & 1U) || reading->raw_temperature) snprintf(temperature, sizeof(temperature), "null");
  else snprintf(temperature, sizeof(temperature), "%d", (int)reading->temperature_centi_c);
  if (reading->faults & 2U) snprintf(light, sizeof(light), "null");
  else snprintf(light, sizeof(light), "%u", (unsigned int)reading->light_raw);
  int length = snprintf(out, capacity,
      "{\"data\":{\"temperature_centi_c\":%s,\"light_raw\":%s,"
      "\"alarm\":%s,\"simulated\":%s,\"boot_id\":\"%08" PRIx32
      "\",\"sequence\":%" PRIu32 ",\"source_uptime_ms\":%" PRIu32
      ",\"sample_unix_ms\":%" PRIu64 ",\"temperature_fault\":%s,\"light_fault\":%s,\"temperature_mode\":\"%s\",\"temperature_raw\":%s,\"threshold_applied\":null,\"light_threshold_applied\":%s,\"temperature_threshold_applied\":%s,\"threshold_command_applied\":%s,\"split_thresholds_supported\":%s,\"buzzer_supported\":%s,\"buzzer_command_applied\":%" PRIu32 ",\"buzzer_test_active\":%s}}",
      temperature, light,
      reading->alarm ? "true" : "false", reading->simulated ? "true" : "false",
      bootId, reading->sequence, reading->uptime_ms, sampleUnixMs,
      (reading->faults & 1U) ? "true" : "false",
      (reading->faults & 2U) ? "true" : "false",
      reading->raw_temperature ? "raw" : "celsius", raw, light_limit, temperature_limit, command,
      reading->split_thresholds_supported ? "true" : "false",
      reading->buzzer_supported ? "true" : "false", reading->buzzer_command_id,
      reading->buzzer_test ? "true" : "false");
  if (length < 0 || (size_t)length >= capacity) { out[0] = '\0'; return 0U; }
  return (size_t)length;
}

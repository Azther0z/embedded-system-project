#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct {
  uint32_t sequence, uptime_ms;
  int16_t temperature_centi_c;
  uint16_t light_raw;
  uint8_t alarm, simulated, faults, raw_temperature;
  uint16_t temperature_raw;
  uint16_t light_threshold;
  uint32_t command_id;
  uint32_t buzzer_command_id;
  uint8_t buzzer_test, buzzer_supported, split_thresholds_supported;
  uint16_t temperature_threshold;
} BridgeReading;

// Decimal fields only: no whitespace, signs on unsigned values, or overflow.
static inline bool bridgeUnsigned(const char **cursor, uint32_t limit, uint32_t *value)
{
  const char *p = *cursor;
  uint32_t n = 0;
  if (*p < '0' || *p > '9') return false;
  while (*p >= '0' && *p <= '9') {
    uint32_t digit = (uint32_t)(*p++ - '0');
    if (digit > limit || n > (limit - digit) / 10U) return false;
    n = n * 10U + digit;
  }
  *cursor = p;
  *value = n;
  return true;
}

static inline bool bridgeLiteral(const char **cursor, const char *literal)
{
  size_t n = strlen(literal);
  if (strncmp(*cursor, literal, n) != 0) return false;
  *cursor += n;
  return true;
}

// Input excludes newline. Commit the output only after every field is valid.
static inline bool parseBridgeFrame(const char *p, BridgeReading *out)
{
  BridgeReading r = {0};
  uint32_t value, version;
  bool negative;
  if (!p || !out || !bridgeLiteral(&p, "V=") ||
      !bridgeUnsigned(&p, 6U, &version) || version < 1U ||
      !bridgeLiteral(&p, ",SEQ=") ||
      !bridgeUnsigned(&p, UINT32_MAX, &r.sequence) ||
      !bridgeLiteral(&p, ",MS=") ||
      !bridgeUnsigned(&p, UINT32_MAX, &r.uptime_ms) ||
      !bridgeLiteral(&p, ",TEMP_CENTI=")) return false;
  negative = *p == '-';
  if (negative) ++p;
  if (!bridgeUnsigned(&p, negative ? 32768U : 32767U, &value)) return false;
  r.temperature_centi_c = (int16_t)(negative ? -(int32_t)value : (int32_t)value);
  if (!bridgeLiteral(&p, ",LIGHT=") || !bridgeUnsigned(&p, 4095U, &value)) return false;
  r.light_raw = (uint16_t)value;
  if (!bridgeLiteral(&p, ",ALARM=") || !bridgeUnsigned(&p, 1U, &value)) return false;
  r.alarm = (uint8_t)value;
  if (!bridgeLiteral(&p, ",SIM=") || !bridgeUnsigned(&p, 1U, &value)) return false;
  r.simulated = (uint8_t)value;
  if (version >= 2U) {
    if (!bridgeLiteral(&p, ",FAULT=") || !bridgeUnsigned(&p, 3U, &value)) return false;
    r.faults = (uint8_t)value;
  }
  if (version >= 3U) {
    if (!bridgeLiteral(&p, ",TEMP_RAW=") || !bridgeUnsigned(&p, 4095U, &value) ||
        r.simulated) return false;
    r.temperature_raw = (uint16_t)value;
    r.raw_temperature = 1U;
  }
  if (version >= 4U && version <= 5U) {
    if (!bridgeLiteral(&p, ",THRESHOLD=") || !bridgeUnsigned(&p, 4095U, &value) ||
        !value) return false;
    r.light_threshold = r.temperature_threshold = (uint16_t)value;
    if (!bridgeLiteral(&p, ",CMD=") || !bridgeUnsigned(&p, UINT32_MAX, &r.command_id))
      return false;
  }
  if (version == 6U) {
    if (!bridgeLiteral(&p, ",LIGHT_LIMIT=") || !bridgeUnsigned(&p, 4095U, &value) ||
        !value) return false;
    r.light_threshold = (uint16_t)value;
    if (!bridgeLiteral(&p, ",TEMP_LIMIT=") || !bridgeUnsigned(&p, 4095U, &value) ||
        !value) return false;
    r.temperature_threshold = (uint16_t)value;
    if (!bridgeLiteral(&p, ",CMD=") || !bridgeUnsigned(&p, UINT32_MAX, &r.command_id))
      return false;
    r.split_thresholds_supported = 1U;
  }
  if (version >= 5U) {
    if (!bridgeLiteral(&p, ",BUZZ=") || !bridgeUnsigned(&p, UINT32_MAX, &r.buzzer_command_id) ||
        !bridgeLiteral(&p, ",TEST=") || !bridgeUnsigned(&p, 1U, &value)) return false;
    r.buzzer_test = (uint8_t)value;
    r.buzzer_supported = 1U;
  }
  if (*p) return false;
  *out = r;
  return true;
}

typedef struct {
  char line[192];
  size_t used;
  bool discard;
} BridgeLineReader;

// A corrupt or overlong line is discarded through its newline boundary.
static inline bool feedBridgeByte(BridgeLineReader *reader, unsigned char byte,
                                  BridgeReading *out)
{
  if (byte == '\n') {
    bool valid = false;
    reader->line[reader->used] = '\0';
    if (!reader->discard) valid = parseBridgeFrame(reader->line, out);
    reader->used = 0;
    reader->discard = false;
    return valid;
  }
  if (reader->discard) return false;
  if (byte < 32U || byte > 126U || reader->used >= sizeof(reader->line) - 1U) {
    reader->discard = true;
    return false;
  }
  reader->line[reader->used++] = (char)byte;
  return false;
}

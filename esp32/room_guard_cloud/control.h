#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Same bounded command on cloud and UART. No newline in the parser input.
 * SET=id,LIGHT=1..4095,TEMP=1..4095,BOOT=ESP32_boot_decimal,EXPIRES=unix_seconds
 * BUZZ=id,MS=1000,BOOT=ESP32_boot_decimal,EXPIRES=unix_seconds
 * The ESP32 checks the boot and expiry before forwarding. The STM32 has no RTC.
 */
typedef struct {
  uint32_t id, light_threshold, temperature_threshold, boot, expires;
  bool buzz;
} ControlCommand;

static inline bool controlNumber(const char **cursor, const char *prefix,
                                 uint32_t limit, uint32_t *out)
{
  size_t length = strlen(prefix);
  const char *p = *cursor;
  if (strncmp(p, prefix, length)) return false;
  p += length;
  if (*p < '0' || *p > '9') return false;
  uint32_t value = 0;
  while (*p >= '0' && *p <= '9') {
    uint32_t digit = (uint32_t)(*p++ - '0');
    if (digit > limit || value > (limit - digit) / 10U) return false;
    value = value * 10U + digit;
  }
  *cursor = p;
  *out = value;
  return true;
}

static inline bool parseControlCommand(const char *p, ControlCommand *out)
{
  ControlCommand command = {0};
  if (!p || !out) return false;
  command.buzz = strncmp(p, "BUZZ=", 5) == 0;
  if (!controlNumber(&p, command.buzz ? "BUZZ=" : "SET=", UINT32_MAX, &command.id) ||
      !command.id) return false;
  if (command.buzz) {
    uint32_t duration;
    if (!controlNumber(&p, ",MS=", 1000, &duration) || duration != 1000) return false;
  } else if (!controlNumber(&p, ",LIGHT=", 4095, &command.light_threshold) ||
             !command.light_threshold ||
             !controlNumber(&p, ",TEMP=", 4095, &command.temperature_threshold) ||
             !command.temperature_threshold) return false;
  if (!controlNumber(&p, ",BOOT=", UINT32_MAX, &command.boot) ||
      !controlNumber(&p, ",EXPIRES=", UINT32_MAX, &command.expires) || *p) return false;
  *out = command;
  return true;
}

static inline bool controlCommandCurrent(const ControlCommand *command,
                                           uint32_t boot, uint32_t now)
{
  return command->boot == boot && command->expires > now &&
         command->expires - now <= 30U;
}

typedef struct {
  char line[112];
  size_t used;
  bool discard;
} ControlLineReader;

static inline bool feedControlByte(ControlLineReader *reader,
                                     unsigned char byte, ControlCommand *out)
{
  if (byte == '\n') {
    reader->line[reader->used] = '\0';
    bool valid = !reader->discard && parseControlCommand(reader->line, out);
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

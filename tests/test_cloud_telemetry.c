#include "telemetry.h"
#include <assert.h>
#include <string.h>

int main(void)
{
  char payload[320];
  size_t length = formatSimulatedTelemetry(payload, sizeof(payload), 1, 0, 1800000000000ULL);
  assert(length == strlen(payload));
  assert(strcmp(payload, "{\"data\":{\"temperature_centi_c\":2500,\"light_raw\":400,"
      "\"alarm\":false,\"simulated\":true,\"boot_id\":\"00000001\",\"sequence\":0,"
      "\"sample_unix_ms\":1800000000000}}") == 0);
  assert(formatSimulatedTelemetry(payload, length + 1, 1, 0, 1800000000000ULL) == length);
  assert(formatSimulatedTelemetry(payload, length, 1, 0, 1800000000000ULL) == 0);
  assert(payload[0] == '\0');
  assert(formatSimulatedTelemetry(payload, 1, 0, 0, 0) == 0);
  assert(formatSimulatedTelemetry(NULL, 320, 0, 0, 0) == 0);
  assert(formatSimulatedTelemetry(payload, 0, 0, 0, 0) == 0);
  assert(formatSimulatedTelemetry(payload, sizeof(payload), UINT32_MAX, 5, UINT64_MAX));
  assert(strstr(payload, "\"temperature_centi_c\":3100"));
  assert(strstr(payload, "\"alarm\":true"));
  assert(strstr(payload, "\"boot_id\":\"ffffffff\""));
  assert(strstr(payload, "18446744073709551615"));
  assert(formatSimulatedTelemetry(payload, sizeof(payload), 0, 10, 0));
  assert(strstr(payload, "\"temperature_centi_c\":2800"));
  assert(strstr(payload, "\"alarm\":false"));
  puts("cloud telemetry tests passed");
}

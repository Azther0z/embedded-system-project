#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <esp_random.h>
#include <time.h>
#include <sys/time.h>
#include <cJSON.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

#include "secrets.h"
#include "telemetry.h"
#include "control.h"

// Public certificate bundle shipped with the pinned Espressif core.
extern const uint8_t bundleStart[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t bundleEnd[] asm("_binary_x509_crt_bundle_end");
static WiFiClientSecure transport;
static const uint32_t RETRY_MS = 15000U;
static const uint32_t PUBLISH_MS = 1000U;
static uint32_t lastWifiAttempt;
static uint32_t lastPublish;
static uint32_t publishInterval = PUBLISH_MS;
// A separate reader keeps receiving while HTTPS waits on the network.
struct ReceivedSample {
  BridgeReading reading;
  uint32_t receivedMs;
  uint64_t unixMs;
  uint32_t generation;
};
static QueueHandle_t samples;
static uint32_t publishedGeneration;
static const int BRIDGE_RX_PIN = 18;
static const int BRIDGE_TX_PIN = 17;
static const uint32_t SOURCE_STALE_MS = 10000U;
static uint32_t lastCommandPoll;
static uint32_t commandPollInterval = 2000U;
static const char *SHADOW_URL = "https://api.netpie.io/v2/device/shadow/data";

/* Bound decoded HTTP response size, including chunked responses. */
class ShadowBuffer : public Stream {
public:
  char data[3072] = {};
  size_t used = 0;
  bool overflow = false;
  size_t write(uint8_t byte) override {
    if (used >= sizeof(data) - 1U) { overflow = true; return 0; }
    data[used++] = (char)byte;
    data[used] = '\0';
    return 1;
  }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() override {}
};

static void readStm32(void *)
{
  BridgeLineReader reader = {};
  BridgeReading reading, previous = {};
  bool havePrevious = false;
  uint32_t generation = 0;
  for (;;) {
    while (Serial1.available()) {
      if (!feedBridgeByte(&reader, (unsigned char)Serial1.read(), &reading)) continue;
      if (havePrevious && reading.sequence == previous.sequence &&
          reading.uptime_ms == previous.uptime_ms) continue;
      previous = reading;
      havePrevious = true;
      struct timeval stamp;
      gettimeofday(&stamp, NULL);
      ReceivedSample sample = {reading, millis(),
        stamp.tv_sec >= 1767225600LL ?
          (uint64_t)stamp.tv_sec * 1000ULL + (uint64_t)stamp.tv_usec / 1000ULL : 0ULL, ++generation};
      xQueueOverwrite(samples, &sample);
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}
static uint32_t bootId;
static bool ready;
static uint32_t completedCommands[2];

static bool beginShadowRequest(HTTPClient &request)
{
  request.setConnectTimeout(3000);
  request.setTimeout(3000);
  request.setReuse(false);
  request.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
  if (!request.begin(transport, SHADOW_URL)) return false;
  request.addHeader("Authorization", String("Device ") + NETPIE_CLIENT_ID + ":" + NETPIE_TOKEN);
  // Core 3.3.4 clears the bundle callback when a socket stops. Reattach each time.
  transport.setCACertBundle(bundleStart, (size_t)(bundleEnd - bundleStart));
  return true;
}

static void pollControlCommands()
{
  HTTPClient request;
  int status = -1;
  bool validResponse = false;
  ShadowBuffer body;
  if (beginShadowRequest(request)) {
    status = request.GET();
    if (status == 200 && request.getSize() < (int)sizeof(body.data) &&
        request.writeToStream(&body) >= 0 && !body.overflow) {
      cJSON *root = cJSON_ParseWithLength(body.data, body.used);
      cJSON *data = cJSON_GetObjectItemCaseSensitive(root, "data");
      validResponse = cJSON_IsObject(data);
      ReceivedSample current;
      if (xQueuePeek(samples, &current, 0) == pdTRUE && current.reading.light_threshold &&
          (uint32_t)(millis() - current.receivedMs) < SOURCE_STALE_MS) {
        const char *fields[] = {"threshold_request", "buzzer_request"};
        for (unsigned int i = 0; i < 2; ++i) {
          cJSON *item = cJSON_GetObjectItemCaseSensitive(data, fields[i]);
          ControlCommand command;
          if (!cJSON_IsString(item) || !parseControlCommand(item->valuestring, &command) ||
              command.buzz != (i == 1U) ||
              !controlCommandCurrent(&command, bootId, (uint32_t)time(NULL)) ||
              (command.buzz && !current.reading.buzzer_supported) ||
              (!command.buzz && !current.reading.split_thresholds_supported)) continue;
          uint32_t applied = command.buzz ? current.reading.buzzer_command_id :
                                           current.reading.command_id;
          if (applied == command.id &&
              (command.buzz || (current.reading.light_threshold == command.light_threshold &&
                                current.reading.temperature_threshold == command.temperature_threshold)))
            completedCommands[i] = command.id;
          if (completedCommands[i] == command.id) continue;
          /* The STM32 also rejects repeated buzzer IDs: a retry cannot extend a pulse.
           * Newline first resynchronizes after a partial previous UART write. */
          Serial1.write('\n');
          Serial1.print(item->valuestring);
          Serial1.write('\n');
          Serial.printf("%s command forwarded: id=%lu\n",
                        command.buzz ? "Buzzer" : "Threshold", (unsigned long)command.id);
        }
      }
      cJSON_Delete(root);
    }
  }
  request.end();
  transport.stop();
  lastCommandPoll = millis();
  commandPollInterval = validResponse ? 2000U : RETRY_MS;
  if (!validResponse) Serial.printf("Control poll failed: HTTP status %d\n", status);
}

void setup()
{
  Serial.begin(115200);
  // Never wait for a serial monitor: cloud operation is independent of it.
  ready = WIFI_SSID[0] && NETPIE_CLIENT_ID[0] && NETPIE_TOKEN[0];
  if (!ready)
  {
    Serial.println("Setup incomplete: fill the local secrets.h file.");
    return;
  }
  samples = xQueueCreate(1, sizeof(ReceivedSample));
  Serial1.setRxBufferSize(1024);
  Serial1.begin(115200, SERIAL_8N1, BRIDGE_RX_PIN, BRIDGE_TX_PIN);
  if (!samples || xTaskCreate(readStm32, "stm32-reader", 4096, NULL, 1, NULL) != pdPASS) {
    ready = false;
    Serial.println("UART reader setup failed.");
    return;
  }
  bootId = esp_random();
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lastWifiAttempt = millis();
  configTime(0, 0, "pool.ntp.org", "time.google.com");
  transport.setHandshakeTimeout(5);
  transport.setTimeout(5000);
  lastPublish = millis() - PUBLISH_MS;
  lastCommandPoll = millis() - commandPollInterval;
  Serial.println("Waiting for STM32 readings, Wi-Fi, and network time.");
}

void loop()
{
  if (!ready) { delay(10); return; }
  const uint32_t now = millis();
  if (WiFi.status() != WL_CONNECTED)
  {
    transport.stop();
    if ((uint32_t)(now - lastWifiAttempt) >= RETRY_MS)
    {
      lastWifiAttempt = now;
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
      Serial.println("Retrying Wi-Fi.");
    }
    delay(10);
    return;
  }
  // TLS certificate checks and dashboard sample age require a real clock.
  if (time(NULL) < 1767225600LL) { delay(10); return; }
  if ((uint32_t)(millis() - lastCommandPoll) >= commandPollInterval)
    pollControlCommands();
  if ((uint32_t)(now - lastPublish) >= publishInterval)
  {
    char payload[640];
    ReceivedSample sample;
    if (xQueuePeek(samples, &sample, 0) != pdTRUE || !sample.unixMs ||
        sample.generation == publishedGeneration ||
        (uint32_t)(millis() - sample.receivedMs) >= SOURCE_STALE_MS) {
      delay(10);
      return;
    }
    const size_t length = formatBridgeTelemetry(payload, sizeof(payload),
                                                &sample.reading, bootId, sample.unixMs);
    HTTPClient request;
    int status = -1;
    if (length && beginShadowRequest(request))
    {
      // Authorization stays in the TLS-protected header, never the URL or log.
      request.addHeader("Content-Type", "application/json");
      status = request.PUT((uint8_t *)payload, length);
    }
    request.end();
    transport.stop();
    const bool success = status >= 200 && status < 300;
    // Successful cadence is measured from request start, not completion.
    // Slow HTTPS requests send only the latest sample; no catch-up queue.
    lastPublish = success ? now : millis();
    publishInterval = success ? PUBLISH_MS : RETRY_MS;
    if (success) publishedGeneration = sample.generation;
    // Print neither request headers nor response bodies: they may be sensitive.
    Serial.printf("STM32 sample upload HTTP status: %d, MS=%lu, SEQ=%lu\n",
                  status, (unsigned long)millis(),
                  (unsigned long)sample.reading.sequence);
  }
  delay(10);
}

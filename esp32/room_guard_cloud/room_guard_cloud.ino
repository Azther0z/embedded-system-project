#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <esp_random.h>
#include <time.h>
#include <sys/time.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

#include "secrets.h"
#include "telemetry.h"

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
static const uint32_t SOURCE_STALE_MS = 10000U;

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
  Serial1.begin(115200, SERIAL_8N1, BRIDGE_RX_PIN, -1);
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
  if ((uint32_t)(now - lastPublish) >= publishInterval)
  {
    char payload[448];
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
    request.setConnectTimeout(5000);
    request.setTimeout(5000);
    request.setReuse(false);
    request.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
    int status = -1;
    if (length && request.begin(transport,
        "https://api.netpie.io/v2/device/shadow/data"))
    {
      // Authorization stays in the TLS-protected header, never the URL or log.
      request.addHeader("Authorization", String("Device ") +
                        NETPIE_CLIENT_ID + ":" + NETPIE_TOKEN);
      request.addHeader("Content-Type", "application/json");
      // Core 3.3.4 clears the bundle callback when a TLS socket is stopped.
      // Reattach for every request, including recovery after Wi-Fi loss.
      transport.setCACertBundle(bundleStart, (size_t)(bundleEnd - bundleStart));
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

#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/timers.h"
#include "esp_sleep.h"

#define LED_PIN 2        // Onboard LED (GPIO2) or external
#define BUTTON_PIN 0     // Boot button (GPIO0) or external
#define BLINK_MS 200
#define DEBOUNCE_MS 50
#define INTERVAL_MS (10 * 60 * 1000) // 10 minutes

// FreeRTOS timer handle
TimerHandle_t notifyTimer;

// Track last button press for debounce
unsigned long lastButtonPress = 0;

// Blink LED once
void blinkLED() {
  digitalWrite(LED_PIN, HIGH);
  vTaskDelay(pdMS_TO_TICKS(BLINK_MS));
  digitalWrite(LED_PIN, LOW);
}

// Timer callback (called every 10 minutes)
void notifyCallback(TimerHandle_t xTimer) {
  blinkLED();

  // Optional: enter deep sleep for 10 minutes
  esp_sleep_enable_timer_wakeup(INTERVAL_MS * 1000ULL); // microseconds
  esp_deep_sleep_start();
}

// Button ISR
void IRAM_ATTR buttonISR() {
  unsigned long now = millis();
  if (now - lastButtonPress > DEBOUNCE_MS) {
    lastButtonPress = now;

    // Reset the FreeRTOS timer
    if (xTimerIsTimerActive(notifyTimer)) {
      xTimerStop(notifyTimer, 0);
    }
    xTimerStart(notifyTimer, 0);
  }
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Attach interrupt for button press
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), buttonISR, FALLING);

  // Create FreeRTOS timer (single-shot, auto-reload disabled)
  notifyTimer = xTimerCreate(
    "Notifier",
    pdMS_TO_TICKS(INTERVAL_MS),
    pdFALSE,   // one-shot
    (void*)0,
    notifyCallback
  );

  if (notifyTimer != NULL) {
    xTimerStart(notifyTimer, 0); // Start first 10-min countdown
  }
}

void loop() {
  // Nothing here — handled by FreeRTOS timer and ISR
}
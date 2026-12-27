// Naps: between two moments the whole chip sleeps for some milliseconds. The radio wakes it for each meeting with the phone, a finger and
// the button wake it at once. The ready-made libraries of the Arduino boards cannot do that; ../library/ builds ones that can. With the
// ready-made ones only the speed changes, as before.
#pragma once
#include <Arduino.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#if CONFIG_PM_ENABLE
#include <esp_pm.h>
#endif
class Nap {
  static inline TaskHandle_t finger_ = nullptr; static inline gpio_num_t touch_, key_;
  static inline volatile bool on = false;
  static void touched() { BaseType_t woke = pdFALSE; if (on) gpio_intr_disable(touch_); vTaskNotifyGiveFromISR(finger_, &woke); if (woke) portYIELD_FROM_ISR(); }
  static void pressed() { BaseType_t woke = pdFALSE; gpio_intr_disable(key_); xSemaphoreGiveFromISR(stirs, &woke); if (woke) portYIELD_FROM_ISR(); }
#if CONFIG_PM_ENABLE
  static esp_err_t ended(int64_t us, void *) { // the touch chip pulls its line for a millisecond only: it may be over when the chip is awake again
    if (us <= 0) { missed = missed + 1; return ESP_OK; } // it wanted to, but there was already something to do
    if (esp_sleep_get_wakeup_causes() & BIT(ESP_SLEEP_WAKEUP_UNDEFINED)) { refused = refused + 1; if (!gpio_get_level(touch_)) byTouch = byTouch + 1; if (!gpio_get_level(key_)) byKey = byKey + 1; return ESP_OK; } // something wanted it awake already
    slept = slept + uint32_t(us); many = many + 1; if (us > 15000) longs = longs + 1;
    const uint32_t why_ = esp_sleep_get_wakeup_causes(); for (int i = 0; i < 16; i++) if (why_ >> i & 1) why[i] = why[i] + 1;
    if (esp_sleep_get_wakeup_causes() & BIT(ESP_SLEEP_WAKEUP_GPIO)) { BaseType_t woke = pdFALSE; byPin = byPin + 1; vTaskNotifyGiveFromISR(finger_, &woke); xSemaphoreGiveFromISR(stirs, &woke); }
    return ESP_OK;
  }
#endif
public:
  static inline SemaphoreHandle_t stirs = nullptr;                 // loop() is wanted now
  static inline volatile uint32_t slept = 0, many = 0, byPin = 0, longs = 0, missed = 0, refused = 0, byTouch = 0, byKey = 0, during = 0, since = 0, why[16] = {}; // during: milliseconds in which it was allowed to sleep  // microseconds asleep (starts anew after 71 minutes), how often, ended by finger or button
  static bool can() {
#if CONFIG_PM_ENABLE
    return true;
#else
    return false;
#endif
  }
  static void begin(TaskHandle_t finger, int touch, int key) {
    finger_ = finger; touch_ = gpio_num_t(touch); key_ = gpio_num_t(key); stirs = xSemaphoreCreateBinary();
    attachInterrupt(touch, touched, FALLING); attachInterrupt(key, pressed, FALLING); gpio_intr_disable(key_);
#if CONFIG_PM_ENABLE
    for (int pin = 0; pin <= 48; pin++) if (pin < 19 || pin > 37) gpio_sleep_sel_dis(gpio_num_t(pin)); // every wire keeps in sleep what it was. 19 and 20 are the cable, the rest up to 37 the memories
    esp_sleep_enable_gpio_wakeup();
    esp_pm_sleep_cbs_register_config_t how = {}; how.exit_cb = ended; esp_pm_light_sleep_register_cbs(&how);
#endif
  }
  static void speed(int most, bool naps) { // how fast it works. While it waits it is slower by itself. While it records, the sound's driver keeps it from sleeping; then it is only as slow as can be
#if CONFIG_PM_ENABLE
    if (naps != on) {
      gpio_intr_disable(touch_); gpio_intr_disable(key_);
      if (naps) { gpio_wakeup_enable(touch_, GPIO_INTR_LOW_LEVEL); gpio_wakeup_enable(key_, GPIO_INTR_LOW_LEVEL); }
      else { gpio_wakeup_disable(touch_); gpio_wakeup_disable(key_); gpio_set_intr_type(touch_, GPIO_INTR_NEGEDGE); }
      if (naps) since = millis(); else during = during + (millis() - since);
      on = naps; gpio_intr_enable(touch_); if (naps) gpio_intr_enable(key_);
    }
    const esp_pm_config_t how = {.max_freq_mhz = most, .min_freq_mhz = naps ? 40 : 80, .light_sleep_enable = naps}; esp_pm_configure(&how);
#else
    setCpuFrequencyMhz(most);
#endif
  }
  static bool naps() { return on; }
  static void listens() { if (on) line(touch_), line(key_); }      // after a line was let go again
  static void line(gpio_num_t pin) {
#if CONFIG_PM_ENABLE
    if (gpio_get_level(pin)) { gpio_wakeup_enable(pin, GPIO_INTR_LOW_LEVEL); gpio_intr_enable(pin); } else gpio_wakeup_disable(pin); // one that stays down must not keep it awake; it is looked at 5 times a second anyway
#endif
  }
  static void stir() { if (stirs) xSemaphoreGive(stirs); }
  static void wait(int ms) { if (on) { listens(); xSemaphoreTake(stirs, pdMS_TO_TICKS(ms)); } else delay(ms); } // loop() only
};

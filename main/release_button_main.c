#include "api.c"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h" // IWYU pragma: keep
#include "freertos/task.h"
#include "wifi.c"
#include <inttypes.h>
#include <stdio.h>

#define GPIO_INPUT_IO_0 4
#define GPIO_INPUT_IO_1 5
#define GPIO_INPUT_PIN_SEL ((1ULL << GPIO_INPUT_IO_0) | (1ULL << GPIO_INPUT_IO_1))

#define GPIO_LED_IO 2
#define GPIO_OUTPUT_PIN_SEL (1ULL << GPIO_LED_IO)

void app_main(void) {
  printf("Hello world!\n");

  connect_wifi();

  gpio_config_t io_conf = {.intr_type = GPIO_INTR_DISABLE,
                           .mode = GPIO_MODE_INPUT,
                           .pin_bit_mask = GPIO_INPUT_PIN_SEL,
                           .pull_up_en = GPIO_PULLUP_ENABLE,
                           .pull_down_en = GPIO_PULLDOWN_DISABLE};
  gpio_config(&io_conf);

  gpio_config_t led_conf = {.intr_type = GPIO_INTR_DISABLE,
                            .mode = GPIO_MODE_OUTPUT,
                            .pin_bit_mask = GPIO_OUTPUT_PIN_SEL,
                            .pull_up_en = GPIO_PULLUP_DISABLE,
                            .pull_down_en = GPIO_PULLDOWN_DISABLE};
  gpio_config(&led_conf);

  while (1) {
    if (gpio_get_level(GPIO_INPUT_IO_0) == 0) { // LOW = pressed
      printf("Button pressed!\n");
      for (int i = 0; i < 3; ++i) {
        gpio_set_level(GPIO_LED_IO, 1);
        vTaskDelay(100 / portTICK_PERIOD_MS);
        gpio_set_level(GPIO_LED_IO, 0);
        vTaskDelay(100 / portTICK_PERIOD_MS);

        http_header_t headers[] = {{"Content-Type", "application/json"}, {"Authorization", "Bearer token"}};
        http_post("https://github.com", "{}", headers, 2);
      }
      vTaskDelay(200 / portTICK_PERIOD_MS); // debounce
      while (gpio_get_level(GPIO_INPUT_IO_0) == 0) {
        vTaskDelay(10 / portTICK_PERIOD_MS);
      }
    }
    vTaskDelay(10 / portTICK_PERIOD_MS);
  }
}

#include "driver/gpio.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"
#include <inttypes.h>
#include <stdio.h>

#define GPIO_INPUT_IO_0 4
#define GPIO_INPUT_IO_1 5
#define GPIO_INPUT_PIN_SEL                                                     \
  ((1ULL << GPIO_INPUT_IO_0) | (1ULL << GPIO_INPUT_IO_1))

void app_main(void) {
  printf("Hello world!\n");

  gpio_config_t io_conf = {.intr_type = GPIO_INTR_DISABLE,
                           .mode = GPIO_MODE_INPUT,
                           .pin_bit_mask = GPIO_INPUT_PIN_SEL,
                           .pull_up_en = GPIO_PULLUP_ENABLE,
                           .pull_down_en = GPIO_PULLDOWN_DISABLE};
  gpio_config(&io_conf);

  while (1) {
    if (gpio_get_level(GPIO_INPUT_IO_0) == 0) { // LOW = pressed
      printf("Button pressed!\n");
      vTaskDelay(200 / portTICK_PERIOD_MS); // debounce
      while (gpio_get_level(GPIO_INPUT_IO_0) == 0) {
        vTaskDelay(10 / portTICK_PERIOD_MS);
      }
    }
    vTaskDelay(10 / portTICK_PERIOD_MS);
  }
}

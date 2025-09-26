#include "api.c"
#include "config.c"
#include "display.c"
#include "driver/gpio.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h" // IWYU pragma: keep
#include "freertos/task.h"
#include "server.c"
#include "wifi.c"
#include <inttypes.h>
#include <stdio.h>

#define GPIO_INPUT_IO_0 4
#define GPIO_INPUT_IO_1 5
#define GPIO_LED_IO 2
#define GPIO_INPUT_PIN_SEL ((1ULL << GPIO_INPUT_IO_0) | (1ULL << GPIO_INPUT_IO_1))
#define GPIO_OUTPUT_PIN_SEL (1ULL << GPIO_LED_IO)

volatile bool led_blinking = false;
void led_task(void *pvParameter) {
  while (1) {
    if (led_blinking) {
      gpio_set_level(GPIO_LED_IO, 1);
      vTaskDelay(300 / portTICK_PERIOD_MS);
      gpio_set_level(GPIO_LED_IO, 0);
      vTaskDelay(300 / portTICK_PERIOD_MS);
    } else {
      gpio_set_level(GPIO_LED_IO, 1);
      vTaskDelay(300 / portTICK_PERIOD_MS);
    }
  }
}

void app_main(void) {
  printf("Hello world!\n");

  struct Config *config = malloc(sizeof(struct Config));
  struct WifiConResponse *wifi_config = malloc(sizeof(struct WifiConResponse));

  init_config();

  init_display();
  write_message_to_display("Starting...");

  connect_wifi(wifi_config);

  if (!wifi_config->success) {
    char msg[30 + strlen(wifi_config->ssid)];
    sprintf(msg, "WiFi Connection Failed for %s", wifi_config->ssid);
    write_message_to_display(msg);
    return;
  }

  char ip_str[20];
  sprintf(ip_str, "IP: %d.%d.%d.%d", wifi_config->ip & 0xFF, (wifi_config->ip >> 8) & 0xFF,
          (wifi_config->ip >> 16) & 0xFF, (wifi_config->ip >> 24) & 0xFF);

  server_start();

  write_message_to_display(ip_str);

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

  xTaskCreate(&led_task, "led_task", 2048, NULL, 5, NULL);

  while (1) {
    if (gpio_get_level(GPIO_INPUT_IO_0) == 0) { // LOW = pressed
      printf("Button pressed!\n");
      write_message_to_display("Releasing...");

      led_blinking = true;
      read_config_from_memory(config, 0);

      if (config->username[0] == '\0') {
        printf("Config not set. Please set config via the web interface.\n");
        char msg[60 + strlen(ip_str)];
        sprintf(msg, "Config not set. Set config via web interface at %s", ip_str);
        write_message_to_display(msg);
        vTaskDelay(2000 / portTICK_PERIOD_MS);
        continue;
      }

      esp_err_t err;
      bool all_success = true;
      int count = config->count;
      for (int i = 0; i < count; i++) {
        read_config_from_memory(config, i);
        err = dispatch_gh_action(config->username, config->repo, config->workflow, config->body, config->token);
        if (err != ESP_OK) {
          all_success = false;
          printf("Failed to dispatch for repo %s: %s (%d)\n", config->repo, esp_err_to_name(err), err);
          char msg[70 + strlen(config->workflow) + strlen(config->repo) + strlen(esp_err_to_name(err))];
          sprintf(msg, "Failed to dispatch for repo %s: %s (%d)", config->repo, esp_err_to_name(err), err);
          write_message_to_display(msg);
          break;
        }

        vTaskDelay(1000 / portTICK_PERIOD_MS);
      }

      led_blinking = false;
      if (all_success) {
        write_message_to_display("Released!");
      }

      vTaskDelay(200 / portTICK_PERIOD_MS); // debounce
      while (gpio_get_level(GPIO_INPUT_IO_0) == 0) {
        vTaskDelay(10 / portTICK_PERIOD_MS);
      }
    }
    vTaskDelay(10 / portTICK_PERIOD_MS);
  }
}

#include "api.c"
#include "config.c"
#include "display.c"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h" // IWYU pragma: keep
#include "freertos/task.h"
#include "server.c"
#include "wifi.c"
#include <inttypes.h>
#include <stdio.h>

#define GPIO_INPUT_IO_0 4
#define GPIO_INPUT_IO_1 5
#define GPIO_INPUT_PIN_SEL ((1ULL << GPIO_INPUT_IO_0) | (1ULL << GPIO_INPUT_IO_1))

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

  while (1) {
    if (gpio_get_level(GPIO_INPUT_IO_0) == 0) { // LOW = pressed
      printf("Button pressed!\n");

      read_config_from_memory(config, 0);

      if (config->username[0] == '\0') {
        printf("Config not set. Please set config via the web interface.\n");
        char msg[60 + strlen(ip_str)];
        sprintf(msg, "Config not set. Set config via web interface at %s", ip_str);
        write_message_to_display(msg);
        vTaskDelay(2000 / portTICK_PERIOD_MS);
        continue;
      }

      for (int i = 0; i < config->count; i++) {
        read_config_from_memory(config, 0);
        dispatch_gh_action(config->username, config->repo, config->workflow, config->body, config->token);
      }

      vTaskDelay(200 / portTICK_PERIOD_MS); // debounce
      while (gpio_get_level(GPIO_INPUT_IO_0) == 0) {
        vTaskDelay(10 / portTICK_PERIOD_MS);
      }
    }
    vTaskDelay(10 / portTICK_PERIOD_MS);
  }
}

#pragma once
#include "nvs.h"
#include "nvs_flash.h"
#include <stdio.h>
#include <string.h>

struct Config {
  char username[64];
  char repo[64];
  char workflow[64];
  char token[128];
};

void save_config_to_memory(struct Config *config) {
  nvs_handle_t my_handle;
  esp_err_t err = nvs_open("storage", NVS_READWRITE, &my_handle);
  if (err != ESP_OK) {
    printf("Error (%s) opening NVS handle!\n", esp_err_to_name(err));
    return;
  }

  nvs_set_str(my_handle, "username", config->username);
  nvs_set_str(my_handle, "repo", config->repo);
  nvs_set_str(my_handle, "workflow", config->workflow);
  nvs_set_str(my_handle, "token", config->token);
  nvs_set_str(my_handle, "isInit", "true");

  err = nvs_commit(my_handle);
  if (err != ESP_OK) {
    printf("Error (%s) committing NVS!\n", esp_err_to_name(err));
  }

  nvs_close(my_handle);
  printf("Config saved to NVS.\n");
}

void read_config_from_memory(struct Config *config) {
  nvs_handle_t my_handle;
  esp_err_t err = nvs_open("storage", NVS_READONLY, &my_handle);
  if (err != ESP_OK) {
    printf("Error (%s) opening NVS handle!\n", esp_err_to_name(err));
    return;
  }

  size_t required_size;

  required_size = sizeof(char) * 5;
  err = nvs_get_str(my_handle, "isInit", NULL, &required_size);
  if (err == ESP_ERR_NVS_NOT_FOUND) {
    printf("Config not found in NVS. Using defaults.\n");
    config->username[0] = '\0';
    config->repo[0] = '\0';
    config->workflow[0] = '\0';
    config->token[0] = '\0';
    return;
  }

  required_size = sizeof(config->username);
  err = nvs_get_str(my_handle, "username", config->username, &required_size);
  if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
    printf("Error (%s) reading username from NVS!\n", esp_err_to_name(err));
  }

  required_size = sizeof(config->repo);
  err = nvs_get_str(my_handle, "repo", config->repo, &required_size);
  if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
    printf("Error (%s) reading repo from NVS!\n", esp_err_to_name(err));
  }

  required_size = sizeof(config->workflow);
  err = nvs_get_str(my_handle, "workflow", config->workflow, &required_size);
  if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
    printf("Error (%s) reading workflow from NVS!\n", esp_err_to_name(err));
  }

  required_size = sizeof(config->token);
  err = nvs_get_str(my_handle, "token", config->token, &required_size);
  if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
    printf("Error (%s) reading token from NVS!\n", esp_err_to_name(err));
  }

  int token_len = strlen(config->token);
  printf("Config from memory: user='%s', repo='%s', workflow='%s', tokenLen='%d'\n", config->username, config->repo,
         config->workflow, token_len);

  nvs_close(my_handle);
}

void parse_and_save_config(const char *configStr) {
  struct Config *config = malloc(sizeof(struct Config));
  sscanf(configStr, "%63[^,],%63[^,],%63[^,],%127[^,]", config->username, config->repo, config->workflow,
         config->token);

  printf("Parsed config: user='%s', repo='%s', workflow='%s', token='***'\n", config->username, config->repo,
         config->workflow);

  save_config_to_memory(config);
}

void init_config() {
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    err = nvs_flash_init();
  }
  ESP_ERROR_CHECK(err);
}

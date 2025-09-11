#pragma once
#include "nvs.h"
#include "nvs_flash.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_REPOS 20

struct Config {
  char username[64];
  char repo[64];
  char workflow[64];
  char body[256];
  char token[128];
  int index;
  int count;
};

void save_config_to_memory(struct Config *config) {
  nvs_handle_t my_handle;
  esp_err_t err = nvs_open("storage", NVS_READWRITE, &my_handle);
  if (err != ESP_OK) {
    printf("Error (%s) opening NVS handle!\n", esp_err_to_name(err));
    return;
  }

  char count[3];
  itoa(config->count, count, 10);
  nvs_set_str(my_handle, "username", config->username);
  nvs_set_str(my_handle, "token", config->token);
  nvs_set_str(my_handle, "count", count);
  nvs_set_str(my_handle, "isInit", "true");

  char key[10];
  int i = config->index;
  sprintf(key, "repo%d", i);
  nvs_set_str(my_handle, key, config->repo);
  sprintf(key, "workflow%d", i);
  nvs_set_str(my_handle, key, config->workflow);
  sprintf(key, "body%d", i);
  nvs_set_str(my_handle, key, config->body);

  err = nvs_commit(my_handle);
  if (err != ESP_OK) {
    printf("Error (%s) committing NVS!\n", esp_err_to_name(err));
  }

  nvs_close(my_handle);
  printf("Config saved to NVS.\n");
}

void read_config_from_memory(struct Config *config, int i) {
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
    config->token[0] = '\0';
    return;
  }

  required_size = sizeof(config->username);
  err = nvs_get_str(my_handle, "username", config->username, &required_size);
  if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
    printf("Error (%s) reading username from NVS!\n", esp_err_to_name(err));
  }

  required_size = sizeof(char) * 3;
  char count_str[3];
  err = nvs_get_str(my_handle, "count", count_str, &required_size);
  if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
    printf("Error (%s) reading count from NVS!\n", esp_err_to_name(err));
  } else {
    config->count = atoi(count_str);
  }

  required_size = sizeof(config->token);
  err = nvs_get_str(my_handle, "token", config->token, &required_size);
  if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
    printf("Error (%s) reading token from NVS!\n", esp_err_to_name(err));
  }

  char key[10];

  sprintf(key, "repo%d", i);
  required_size = sizeof(config->repo);
  err = nvs_get_str(my_handle, key, config->repo, &required_size);
  if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
    printf("Error (%s) reading repo from NVS!\n", esp_err_to_name(err));
  }

  sprintf(key, "workflow%d", i);
  required_size = sizeof(config->workflow);
  err = nvs_get_str(my_handle, key, config->workflow, &required_size);
  if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
    printf("Error (%s) reading workflow from NVS!\n", esp_err_to_name(err));
  }

  sprintf(key, "body%d", i);
  required_size = sizeof(config->body);
  err = nvs_get_str(my_handle, key, config->body, &required_size);
  if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
    printf("Error (%s) reading body from NVS!\n", esp_err_to_name(err));
  }

  nvs_close(my_handle);
}

void parse_and_save_config(char *configStr) {
  struct Config *config = malloc(sizeof(struct Config));
  memset(config, 0, sizeof(struct Config));

  char *ptr = configStr;
  config->index = 0;

  // Parse username and token
  char *username = strtok(ptr, ";");
  char *token = strtok(NULL, ";");
  if (username && token) {
    strncpy(config->username, username, sizeof(config->username) - 1);
    strncpy(config->token, token, sizeof(config->token) - 1);
  }

  // Parse repo, workflow, body for each repo
  while (config->index < MAX_REPOS) {
    char *repo = strtok(NULL, ";");
    char *workflow = strtok(NULL, ";");
    char *body = strtok(NULL, ";");
    if (!repo || !workflow || !body)
      break;
    strncpy(config->repo, repo, sizeof(config->repo) - 1);
    strncpy(config->workflow, workflow, sizeof(config->workflow) - 1);
    strncpy(config->body, body, sizeof(config->body) - 1);
    printf("Parsed repo: %s, workflow: %s, body: %s\n", config->repo, config->workflow, config->body);
    save_config_to_memory(config);
    printf("Saved\n");
    config->index++;
  }
  config->count = config->index;

  printf("Parsed config: user=%s, count=%d\n", config->username, config->count);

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

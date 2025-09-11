#include "config.c"
#include "esp_http_server.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include <string.h>

static const char *SERVER_TAG = "HTTP_SERVER";

esp_err_t hello_get_handler(httpd_req_t *req) {
  const char *resp_str = "POST to /config endpoint with this format (up to 10 repos):"
                         "<br />github_username;github_access_token;"
                         "repo1;workflow1;request_body1;"
                         "repo2;workflow2;request_body2<br /></br>"
                         "(use {\"ref\":\"main\",\"inputs\":{}} for body if not sure)";

  httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
  return ESP_OK;
}

esp_err_t echo_post_handler(httpd_req_t *req) {
  int total_len = req->content_len;
  char *buf = malloc(total_len + 1);
  if (!buf) {
    ESP_LOGE(SERVER_TAG, "Failed to allocate memory");
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Memory error");
    return ESP_FAIL;
  }
  int received = 0;
  while (received < total_len) {
    int ret = httpd_req_recv(req, buf + received, total_len - received);
    if (ret <= 0) {
      ESP_LOGE(SERVER_TAG, "Failed to receive body");
      free(buf);
      httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Receive error");
      return ESP_FAIL;
    }
    received += ret;
  }
  buf[total_len] = 0;
  parse_and_save_config(buf);
  free(buf);
  httpd_resp_send(req, "OK", HTTPD_RESP_USE_STRLEN);
  return ESP_OK;
}

httpd_handle_t start_webserver(void) {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  httpd_handle_t server = NULL;
  if (httpd_start(&server, &config) == ESP_OK) {
    httpd_uri_t echo = {.uri = "/config", .method = HTTP_POST, .handler = echo_post_handler, .user_ctx = NULL};
    httpd_uri_t hello = {.uri = "/", .method = HTTP_GET, .handler = hello_get_handler, .user_ctx = NULL};
    httpd_register_uri_handler(server, &echo);
    httpd_register_uri_handler(server, &hello);
    ESP_LOGI(SERVER_TAG, "HTTP server started");
  } else {
    ESP_LOGE(SERVER_TAG, "Failed to start HTTP server");
  }
  return server;
}

void server_start() {
  esp_err_t ret = nvs_flash_init();
  if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    ESP_ERROR_CHECK(nvs_flash_init());
  }
  start_webserver();
}

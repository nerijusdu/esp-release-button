
#include "esp_http_client.h"
#include "esp_log.h"
#include <string.h>

#define MAX_HEADERS 10

typedef struct {
  const char *key;
  const char *value;
} http_header_t;

extern const char server_cert_pem_start[] asm("_binary_gh_cert_pem_start");
extern const char server_cert_pem_end[] asm("_binary_gh_cert_pem_end");

esp_err_t http_post(const char *url, const char *body, http_header_t *headers, size_t num_headers) {
  esp_http_client_config_t config = {
      .url = url,
      .method = HTTP_METHOD_POST,
      .cert_pem = server_cert_pem_start,
  };

  esp_http_client_handle_t client = esp_http_client_init(&config);

  // Set headers
  for (size_t i = 0; i < num_headers && i < MAX_HEADERS; ++i) {
    esp_http_client_set_header(client, headers[i].key, headers[i].value);
  }

  // Set POST body
  esp_http_client_set_post_field(client, body, strlen(body));

  esp_err_t err = esp_http_client_perform(client);

  if (err == ESP_OK) {
    ESP_LOGI("HTTP_WRAPPER", "Status = %d, content_length = %d", esp_http_client_get_status_code(client),
             esp_http_client_get_content_length(client));
  } else {
    ESP_LOGE("HTTP_WRAPPER", "HTTP POST request failed: %s", esp_err_to_name(err));
  }

  esp_http_client_cleanup(client);
  return err;
}

// http_header_t headers[] = {{"Content-Type", "application/json"}, {"Authorization", "Bearer token"}};
// http_post("http://example.com/api", "{\"key\":\"value\"}", headers, 2);

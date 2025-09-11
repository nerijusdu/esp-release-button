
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

  for (size_t i = 0; i < num_headers && i < MAX_HEADERS; ++i) {
    esp_http_client_set_header(client, headers[i].key, headers[i].value);
  }

  printf("Setting body\n");
  esp_http_client_set_post_field(client, body, strlen(body));

  printf("Performing request...\n");
  esp_err_t err = esp_http_client_perform(client);
  printf("Request performed.\n");

  if (err == ESP_OK) {
    int status = esp_http_client_get_status_code(client);
    ESP_LOGI("HTTP_WRAPPER", "Status = %d, content_length = %d", status, esp_http_client_get_content_length(client));
    if (status >= 400) {
      err = status;
    }
  } else {
    ESP_LOGE("HTTP_WRAPPER", "HTTP POST request failed: %s", esp_err_to_name(err));
  }

  esp_http_client_cleanup(client);
  return err;
}

esp_err_t dispatch_gh_action(const char *user, const char *repo, const char *workflow, const char *body,
                             const char *token) {

  int token_length = strlen("Bearer ") + strlen(token) + 1;
  char auth_token[token_length];
  snprintf(auth_token, sizeof(auth_token), "Bearer %s", token);
  http_header_t headers[] = {{"Content-Type", "application/json"},
                             {"Authorization", auth_token},
                             {"Accept", "application/vnd.github+json"},
                             {"X-GitHub-Api-Version", "2022-11-28"}};

  int url_length = 60 + strlen(user) + strlen(repo) + strlen(workflow) + 1;
  char url[url_length];
  snprintf(url, sizeof(url), "https://api.github.com/repos/%s/%s/actions/workflows/%s/dispatches", user, repo,
           workflow);

  printf("Using body: %s %s %s %s\n", user, repo, workflow, body);

  return http_post("https://api.github.com/repos/nerijusdu/dont-call-me/actions/workflows/release-prod.yml/dispatches",
                   body, headers, 4);
}

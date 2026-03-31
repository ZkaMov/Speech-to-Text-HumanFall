#include "http_server.h"
#include "application.h"
#include <esp_log.h>

#define TAG "HttpServer"

esp_err_t FallDetectionServer::TriggerFallHandler(httpd_req_t *req) {
    ESP_LOGI(TAG, "Received trigger_fall POST request");
    
    // Gọi màn hình/logic để kích hoạt báo động
    Application::GetInstance().TriggerFallEmergency();
    
    httpd_resp_send(req, "OK", HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

esp_err_t FallDetectionServer::GetEmergencyStatusHandler(httpd_req_t *req) {
    std::string status = Application::GetInstance().GetEmergencyStatus();
    
    httpd_resp_set_type(req, "text/plain");
    httpd_resp_send(req, status.c_str(), HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

void FallDetectionServer::Start() {
    if (server_ != nullptr) {
        return;
    }

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.max_open_sockets = 5;
    config.lru_purge_enable = true;

    ESP_LOGI(TAG, "Starting HTTP Server on port: '%d'", config.server_port);
    if (httpd_start(&server_, &config) == ESP_OK) {
        httpd_uri_t trigger_fall_uri = {
            .uri       = "/trigger_fall",
            .method    = HTTP_POST,
            .handler   = TriggerFallHandler,
            .user_ctx  = nullptr
        };
        httpd_register_uri_handler(server_, &trigger_fall_uri);

        httpd_uri_t get_status_uri = {
            .uri       = "/get_emergency_status",
            .method    = HTTP_GET,
            .handler   = GetEmergencyStatusHandler,
            .user_ctx  = nullptr
        };
        httpd_register_uri_handler(server_, &get_status_uri);
        
        ESP_LOGI(TAG, "HTTP server endpoints registered");
    } else {
        ESP_LOGE(TAG, "Error starting HTTP server!");
    }
}

void FallDetectionServer::Stop() {
    if (server_) {
        httpd_stop(server_);
        server_ = nullptr;
    }
}

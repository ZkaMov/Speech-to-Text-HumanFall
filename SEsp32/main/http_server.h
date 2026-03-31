#ifndef _HTTP_SERVER_H_
#define _HTTP_SERVER_H_

#include <esp_http_server.h>

class FallDetectionServer {
public:
    static FallDetectionServer& GetInstance() {
        static FallDetectionServer instance;
        return instance;
    }

    void Start();
    void Stop();

private:
    FallDetectionServer() = default;
    ~FallDetectionServer() = default;

    httpd_handle_t server_ = nullptr;

    static esp_err_t TriggerFallHandler(httpd_req_t *req);
    static esp_err_t GetEmergencyStatusHandler(httpd_req_t *req);
};

#endif // _HTTP_SERVER_H_

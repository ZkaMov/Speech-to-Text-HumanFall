#include <WiFi.h>
#include <HTTPClient.h>

// --- THÔNG TIN CẤU HÌNH ---
const char* ssid = "rubberDuck"; 
const char* password = "testerpython";

// QUAN TRỌNG: Bạn phải nạp con Slave trước, lấy IP của nó rồi dán vào đây
const char* slave_ip = "http://10.152.76.248/trigger_fall"; 
const char* slave_status_ip = "http://10.152.76.248/get_emergency_status"; 

// --- CẤU HÌNH PHẦN CỨNG ---
const int BUZZER_PIN = 18; // Chân gắn còi chip (đổi chân tùy cách bạn cắm dây)

void setup() {
  Serial.begin(115200);
  
  // Cấu hình chân còi báo
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW); // Đảm bảo còi tắt lúc mới bật máy

  // Kết nối WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");
  Serial.print("Master IP: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  // Đợi tín hiệu từ Laptop (Python gửi qua Serial)
  if (Serial.available() > 0) {
    String command = Serial.readStringUntil('\n');
    command.trim(); // Xóa khoảng trắng thừa

    if (command == "FALL") {
      Serial.println(">>> Đã phát hiện ngã! Đang báo cho ESP Slave...");
      sendTriggerToSlave();
    }
  }
}

void sendTriggerToSlave() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(slave_ip); // Gọi tới endpoint /trigger_fall của Slave
    
    int httpResponseCode = http.POST(""); // Gửi yêu cầu POST rỗng
    
    if (httpResponseCode > 0) {
      Serial.print("Slave đã nhận lệnh. Bắt đầu theo dõi trạng thái...\n");
      http.end();

      // Bắt đầu vòng lặp Polling để đợi kết quả AI từ Slave
      bool ai_finished = false;
      while (!ai_finished && WiFi.status() == WL_CONNECTED) {
        delay(2000); // Đợi 2s trước mỗi lần hỏi lại
        
        HTTPClient httpGet;
        httpGet.begin(slave_status_ip);
        int getCode = httpGet.GET();
        
        if (getCode > 0) {
          String payload = httpGet.getString();
          payload.trim();
          
          if (payload == "SAFE") {
             Serial.println(">>> Trạng thái chốt: NGƯỜI DÙNG AN TOÀN (SAFE). Trở lại giám sát.");
             Serial.println("RESULT:SAFE"); // Gửi kết quả cuối cùng cho team AI Camera
             ai_finished = true;
          } else if (payload == "SOS") {
             Serial.println(">>> Trạng thái chốt: NGUY HIỂM (SOS)! ĐANG GỌI TRỢ GIÚP!");
             Serial.println("RESULT:FALL"); // Gửi kết quả cuối cùng cho team AI Camera
             // Kích hoạt còi báo động rít lên
             digitalWrite(BUZZER_PIN, HIGH);
             
             // Cho còi kêu liên tục 5 giây (hoặc bạn có thể đổi logic khác)
             delay(5000); 
             // Tắt còi sau 5 giây
             digitalWrite(BUZZER_PIN, LOW);

             ai_finished = true;
          } else {
             // Trạng thái PENDING
             Serial.println("Slave AI đang phân tích... Đợi thêm.");
          }
        } else {
          Serial.println("Lỗi khi kết nối lấy status từ Slave.");
        }
        httpGet.end();
      }
      
    } else {
      Serial.print("Lỗi kết nối tới Slave: ");
      Serial.println(http.errorToString(httpResponseCode).c_str());
      http.end();
    }
  } else {
    Serial.println("WiFi Master bị ngắt kết nối!");
  }
}
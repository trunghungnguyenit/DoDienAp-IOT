#include <WiFi.h>
#include <HTTPClient.h>
#include <PZEM004Tv30.h>

// Thông tin WiFi
// const char* ssid = "FPT WIFI 6";
// const char* password = "0359424229";
const char* ma_phong = "DN001";
const char* ssid = "vivoY15s";
const char* password = "1122334455";

// Địa chỉ API server
//const char* serverUrl = "http://192.168.100.173:5000/api/electricity";
//const char* serverUrl = "https://bephongtro.hoclaptrinhiz.com/api/electricity";
const char* serverUrl = "http://192.168.37.58:5000/api/electricity";

// Khai báo PZEM-004T kết nối UART2 (RX=17, TX=16)
PZEM004Tv30 pzem(Serial2, 16, 17);


// Khai báo hàm connectWiFi trước khi sử dụng
void connectWiFi();

void setup() {
  // Khởi tạo Serial để debug
  Serial.begin(115200);
  
  // Không cần gọi Serial2.begin() vì thư viện PZEM004Tv30 đã xử lý UART
  // Khởi tạo kết nối WiFi
  connectWiFi();
}

void connectWiFi() {
  WiFi.begin(ssid, password);
  Serial.print("Đang kết nối WiFi...");
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) { // Giới hạn 20 lần thử
    delay(500);
    Serial.print(".");
    attempts++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nKết nối WiFi thành công! IP: " + WiFi.localIP().toString());
  } else {
    Serial.println("\nKhông thể kết nối WiFi!");
  }
}

void loop() {
  // Kiểm tra kết nối WiFi
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Mất kết nối WiFi. Đang thử lại...");
    connectWiFi();
    return;
  }

  // Đọc dữ liệu từ PZEM-004T
  float voltage = pzem.voltage();
  float current = pzem.current();
  float power = pzem.power();
  float energy = pzem.energy();
  float frequency = pzem.frequency();
  float powerFactor = pzem.pf();

  // In dữ liệu thô để debug
  Serial.print("Voltage: "); Serial.println(voltage);
  Serial.print("Current: "); Serial.println(current);
  Serial.print("Power: "); Serial.println(power);
  Serial.print("Energy: "); Serial.println(energy);
  Serial.print("Frequency: "); Serial.println(frequency);
  Serial.print("Power Factor: "); Serial.println(powerFactor);

  // Xử lý giá trị NaN
  voltage = isnan(voltage) ? 0 : voltage;
  current = isnan(current) ? 0 : current;
  power = isnan(power) ? 0 : power;
  energy = isnan(energy) ? 0 : energy;
  frequency = isnan(frequency) ? 0 : frequency;
  powerFactor = isnan(powerFactor) ? 0 : powerFactor;

  // Tạo JSON payload
  String jsonPayload = "{\"room_id\":\"" + String(ma_phong) +
                       "\",\"voltage\":" + String(voltage, 2) + 
                       ",\"current\":" + String(current, 2) + 
                       ",\"power\":" + String(power, 2) + 
                       ",\"power_factor\":" + String(powerFactor, 2) + 
                       ",\"frequency\":" + String(frequency, 2) + 
                       ",\"energy\":" + String(energy, 2) + "}";

  // Gửi dữ liệu qua HTTP
  HTTPClient http;
  if (http.begin(serverUrl)) {
    http.addHeader("Content-Type", "application/json");

    Serial.println("Gửi dữ liệu: " + jsonPayload);
    int httpResponseCode = http.POST(jsonPayload);

    if (httpResponseCode > 0) {
      String response = http.getString();
      Serial.println("Phản hồi từ server (Code " + String(httpResponseCode) + "): " + response);
    } else {
      Serial.println("Lỗi gửi dữ liệu! Code: " + String(httpResponseCode));
    }
    http.end();
  } else {
    Serial.println("Không thể kết nối đến server!");
  }

  //delay(5000); // Gửi dữ liệu mỗi 5 giây
  delay(10000); // Gửi dữ liệu mỗi 2 phút
  
}
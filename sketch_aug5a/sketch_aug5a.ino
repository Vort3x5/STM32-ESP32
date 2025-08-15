#include <WiFi.h>
#include <WebServer.h>

// Hotspot settings
const char* ssid = "Robot_Control";
const char* password = "12345678";

// Create web server
WebServer server(80);

// UART for STM32 communication
HardwareSerial stm32Serial(1);
const int RX_PIN = 16;
const int TX_PIN = 17;

// LED state tracking
bool ledState = false;
String lastSTM32Response = "";

void setup() {
  Serial.begin(115200);
  
  // Initialize UART for STM32 communication
  stm32Serial.begin(115200, SERIAL_8N1, RX_PIN, TX_PIN);
  
  // Start hotspot
  WiFi.softAP(ssid, password);
  IPAddress IP = WiFi.softAPIP();
  
  Serial.println("ESP32 Hotspot Started!");
  Serial.println("SSID: " + String(ssid));
  Serial.println("Password: " + String(password));
  Serial.println("Go to: http://" + IP.toString());
  Serial.println("STM32 UART: RX=GPIO16, TX=GPIO17");
  
  // Main page
  server.on("/", HTTP_GET, []() {
    String html = "<!DOCTYPE html><html><head>";
    html += "<title>LED Control</title>";
    html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
    html += "<style>";
    html += "body{font-family:Arial;text-align:center;background:#2c3e50;color:white;padding:20px}";
    html += ".btn{width:150px;height:150px;border:none;border-radius:50%;font-size:20px;margin:20px;cursor:pointer}";
    html += ".off{background:#7f8c8d;color:#2c3e50}";
    html += ".on{background:#f39c12;color:white}";
    html += "h1{font-size:2em}";
    html += ".status{font-size:18px;margin:20px;padding:10px;background:rgba(255,255,255,0.1);border-radius:10px}";
    html += "</style></head><body>";
    html += "<h1>🤖 LED Control</h1>";
    html += "<div class='status' id='status'>LED is " + String(ledState ? "ON" : "OFF") + "</div>";
    html += "<div class='status' style='font-size:14px;opacity:0.8'>STM32: " + lastSTM32Response + "</div>";
    html += "<button class='btn " + String(ledState ? "on" : "off") + "' onclick='toggle()'>💡<br>";
    html += String(ledState ? "ON" : "OFF") + "</button>";
    html += "<script>";
    html += "function toggle(){fetch('/toggle').then(r=>r.text()).then(d=>{";
    html += "setTimeout(()=>location.reload(),500);";
    html += "}).catch(e=>alert('Error'));}";
    html += "</script></body></html>";
    
    server.send(200, "text/html", html);
  });
  
  // Toggle endpoint
  server.on("/toggle", HTTP_GET, []() {
    // Send toggle command to STM32
    stm32Serial.println("LED_TOGGLE");
    Serial.println("Sent to STM32: LED_TOGGLE");
    
    // Wait for response from STM32
    delay(100);
    checkSTM32Response();
    
    server.send(200, "text/plain", ledState ? "ON" : "OFF");
  });
  
  // Status endpoint
  server.on("/status", HTTP_GET, []() {
    // Ask STM32 for status
    stm32Serial.println("STATUS");
    delay(50);
    checkSTM32Response();
    
    server.send(200, "text/plain", ledState ? "ON" : "OFF");
  });
  
  server.begin();
  Serial.println("Server started!");
  
  // Send startup message to STM32
  delay(1000);
  stm32Serial.println("ESP32_READY");
}

void loop() {
  server.handleClient();
  checkSTM32Response();
  delay(10);
}

void checkSTM32Response() {
  if (stm32Serial.available()) {
    String response = stm32Serial.readStringUntil('\n');
    response.trim();
    
    if (response.length() > 0) {
      lastSTM32Response = response;
      Serial.println("STM32 says: " + response);
      
      // Update LED state based on STM32 response
      if (response.indexOf("LED_ON") >= 0) {
        ledState = true;
      } else if (response.indexOf("LED_OFF") >= 0) {
        ledState = false;
      }
    }
  }
}

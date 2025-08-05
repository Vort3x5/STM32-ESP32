#include <WiFi.h>
#include <WebServer.h>

// Hotspot settings
const char* ssid = "Robot_Control";
const char* password = "12345678";

// Create web server
WebServer server(80);

// LED state
bool ledState = false;

void setup() {
  Serial.begin(115200);
  
  // Start hotspot
  WiFi.softAP(ssid, password);
  IPAddress IP = WiFi.softAPIP();
  
  Serial.println("ESP32 Hotspot Started!");
  Serial.println("SSID: " + String(ssid));
  Serial.println("Password: " + String(password));
  Serial.println("Go to: http://" + IP.toString());
  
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
    html += "<button class='btn " + String(ledState ? "on" : "off") + "' onclick='toggle()'>💡<br>";
    html += String(ledState ? "ON" : "OFF") + "</button>";
    html += "<script>";
    html += "function toggle(){fetch('/toggle').then(r=>r.text()).then(d=>{";
    html += "location.reload();";
    html += "}).catch(e=>alert('Error'));}";
    html += "</script></body></html>";
    
    server.send(200, "text/html", html);
  });
  
  // Toggle endpoint
  server.on("/toggle", HTTP_GET, []() {
    ledState = !ledState;
    Serial.println("LED: " + String(ledState ? "ON" : "OFF"));
    server.send(200, "text/plain", ledState ? "ON" : "OFF");
  });
  
  server.begin();
  Serial.println("Server started!");
}

void loop() {
  server.handleClient();
}
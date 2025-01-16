#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>

// WiFi credentials
const char* ssid = "Internet AP";
const char* password = "123456789";

// Pin definitions
#define PHOTORESISTOR_PIN 34
#define DHT_PIN 4
#define SOIL_MOISTURE_PIN 35

WebServer server(80);
DHT dht(DHT_PIN, DHT11);

void setup() {
  Serial.begin(115200);
  pinMode(PHOTORESISTOR_PIN, INPUT);
  pinMode(SOIL_MOISTURE_PIN, INPUT);
  dht.begin();
  
  WiFi.setHostname("plant-master");
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected to WiFi");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.begin();
}

void loop() {
  server.handleClient();
  delay(100);
}

void handleRoot() {
   String html = "<!DOCTYPE html><html><head>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<title>Plant Monitor Dashboard</title>";
  html += "<link href='https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.0.0/css/all.min.css' rel='stylesheet'>";
  html += "<style>";
  html += "* { margin: 0; padding: 0; box-sizing: border-box; }";
  html += "body { font-family: 'Segoe UI', Arial, sans-serif; background: #f5f5f5; padding: 20px; color: #333D29; }";
  html += "h1 { color: #582F0E; text-align: center; margin-bottom: 30px; text-shadow: 1px 1px 1px rgba(255,255,255,0.2); }";
  html += ".dashboard { max-width: 800px; margin: 0 auto; display: grid; gap: 20px; }";
  html += ".card { background: #E6E2D3; padding: 20px; border-radius: 15px; box-shadow: 0 4px 6px rgba(88,47,14,0.2); }";
  html += ".card-header { display: flex; align-items: center; margin-bottom: 15px; }";
  html += ".card-header i { font-size: 24px; margin-right: 10px; color: #7F4F24; }";
  html += ".card-title { font-size: 1.2em; color: #582F0E; }";
  html += ".bar-container { background: #C2C5AA; height: 20px; border-radius: 10px; overflow: hidden; position: relative; }";
  html += ".bar { height: 100%; transition: width 0.3s ease; position: relative; }";
  html += ".bar-label { position: absolute; right: 10px; top: 50%; transform: translateY(-50%); color: #E6E2D3; text-shadow: 1px 1px 1px rgba(0,0,0,0.3); }";
  html += ".value-label { text-align: right; margin-top: 5px; color: #656D4A; font-size: 0.9em; }";
  html += "</style>";
  
  html += "<script>";
  html += "function updateData() {";
  html += "  fetch('/data')";
  html += "    .then(response => response.json())";
  html += "    .then(data => {";
  html += "      // Light Level";
  html += "      const lightBar = document.getElementById('light-bar');";
  html += "      const lightLabel = document.getElementById('light-label');";
  html += "      lightBar.style.width = data.light + '%';";
  html += "      lightBar.style.background = `linear-gradient(to right, #333D29 ${data.light}%, #936639 ${data.light}%)`;";
  html += "      lightLabel.textContent = data.light.toFixed(1) + '%';";
  
  html += "      // Temperature";
  html += "      const temp = data.temperature;";
  html += "      const tempPercent = ((temp - 10) / 30) * 100;";
  html += "      const tempBar = document.getElementById('temp-bar');";
  html += "      const tempLabel = document.getElementById('temp-label');";
  html += "      tempBar.style.width = tempPercent + '%';";
  html += "      if (temp < 18) tempBar.style.background = '#7F4F24';";
  html += "      else if (temp > 28) tempBar.style.background = '#582F0E';";
  html += "      else tempBar.style.background = '#A4AC86';";
  html += "      tempLabel.textContent = temp.toFixed(1) + '°C';";
  
  html += "      // Humidity";
  html += "      const humBar = document.getElementById('humidity-bar');";
  html += "      const humLabel = document.getElementById('humidity-label');";
  html += "      humBar.style.width = data.humidity + '%';";
  html += "      if (data.humidity < 40) humBar.style.background = '#7F4F24';";
  html += "      else if (data.humidity > 70) humBar.style.background = '#656D4A';";
  html += "      else humBar.style.background = '#A4AC86';";
  html += "      humLabel.textContent = data.humidity.toFixed(1) + '%';";
  
  html += "      // Soil Moisture";
  html += "      const moistBar = document.getElementById('moisture-bar');";
  html += "      const moistLabel = document.getElementById('moisture-label');";
  html += "      moistBar.style.width = data.moisture + '%';";
  html += "      if (data.moisture < 30) moistBar.style.background = '#7F4F24';";
  html += "      else if (data.moisture > 70) moistBar.style.background = '#656D4A';";
  html += "      else moistBar.style.background = '#A4AC86';";
  html += "      moistLabel.textContent = data.moisture.toFixed(1) + '%';";
  html += "    });";
  html += "}";
  html += "setInterval(updateData, 2000);";
  html += "</script>";
  html += "</head><body>";
  
  html += "<h1><i class='fas fa-leaf'></i> Plant Master</h1>";
  html += "<div class='dashboard'>";
  
  // Light Level Card
  html += "<div class='card'>";
  html += "<div class='card-header'><i class='fas fa-sun'></i><h2 class='card-title'>Light Level</h2></div>";
  html += "<div class='bar-container'>";
  html += "<div id='light-bar' class='bar'><span id='light-label' class='bar-label'>--</span></div>";
  html += "</div>";
  html += "<div class='value-label'>Dark - Light</div>";
  html += "</div>";
  
  // Temperature Card
  html += "<div class='card'>";
  html += "<div class='card-header'><i class='fas fa-thermometer-half'></i><h2 class='card-title'>Temperature</h2></div>";
  html += "<div class='bar-container'>";
  html += "<div id='temp-bar' class='bar'><span id='temp-label' class='bar-label'>--</span></div>";
  html += "</div>";
  html += "<div class='value-label'>Optimal: 17 &deg;C - 28&deg;C</div>";
  html += "</div>";
  
  // Humidity Card
  html += "<div class='card'>";
  html += "<div class='card-header'><i class='fas fa-tint'></i><h2 class='card-title'>Humidity</h2></div>";
  html += "<div class='bar-container'>";
  html += "<div id='humidity-bar' class='bar'><span id='humidity-label' class='bar-label'>--</span></div>";
  html += "</div>";
  html += "<div class='value-label'>Optimal: 40% - 70%</div>";
  html += "</div>";
  
  // Soil Moisture Card
  html += "<div class='card'>";
  html += "<div class='card-header'><i class='fas fa-water'></i><h2 class='card-title'>Soil Moisture</h2></div>";
  html += "<div class='bar-container'>";
  html += "<div id='moisture-bar' class='bar'><span id='moisture-label' class='bar-label'>--</span></div>";
  html += "</div>";
  html += "<div class='value-label'>Optimal: 30% - 70%</div>";
  html += "</div>";

  html += "</div></body></html>";
  
  server.send(200, "text/html", html);
}

void handleData() {
  float light = map(analogRead(PHOTORESISTOR_PIN), 0, 4095, 100, 0);
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  float moisture = map(analogRead(SOIL_MOISTURE_PIN), 4095, 0, 0, 100);
  
  String json = "{";
  json += "\"light\":" + String(light) + ",";
  json += "\"temperature\":" + String(temperature) + ",";
  json += "\"humidity\":" + String(humidity) + ",";
  json += "\"moisture\":" + String(moisture);
  json += "}";
  
  server.send(200, "application/json", json);
}
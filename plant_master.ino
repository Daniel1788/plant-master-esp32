#include <WiFi.h>
#include <DHT.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
String message = ""; 

// WiFi credentials
const char* ssid = "Internet AP";
const char* password = "123456789";

// DHT11 setup
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// Create AsyncWebServer object on port 80
AsyncWebServer server(80);

// HTML content
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head>
<meta name='viewport' content='width=device-width, initial-scale=1.0'>
<title>Plant master</title>
<link href='https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.0.0/css/all.min.css' rel='stylesheet'>
<style>
* { margin: 0; padding: 0; box-sizing: border-box; }
body { font-family: 'Segoe UI', Arial, sans-serif; background: #f5f5f5; padding: 20px; color: #333D29; }
h1 { color: #582F0E; text-align: center; margin-bottom: 30px; text-shadow: 1px 1px 1px rgba(255,255,255,0.2); }
.dashboard { max-width: 800px; margin: 0 auto; display: grid; gap: 20px; }
.card { background: #E6E2D3; padding: 20px; border-radius: 15px; box-shadow: 0 4px 6px rgba(88,47,14,0.2); }
.card-header { display: flex; align-items: center; margin-bottom: 15px; }
.card-header i { font-size: 24px; margin-right: 10px; color: #7F4F24; }
.card-title { font-size: 1.2em; color: #582F0E; }
.bar-container { background: #C2C5AA; height: 20px; border-radius: 10px; overflow: hidden; position: relative; margin: 5px 0; }
.bar { height: 100%; transition: width 0.3s ease; position: relative; }
.bar-label { position: absolute; right: 10px; top: 50%; transform: translateY(-50%); color: #E6E2D3; text-shadow: 1px 1px 1px rgba(0,0,0,0.3); }
.value-label { text-align: right; margin-top: 5px; color: #656D4A; font-size: 0.9em; }
.range-labels { display: flex; justify-content: space-between; margin-bottom: 5px; font-size: 0.8em; color: #656D4A; }
</style>

<script>
function updateData() {
  fetch('/data')
    .then(response => response.json())
    .then(data => {
      // Temperature
      const temp = data.temperature;
      const tempPercent = Math.min(Math.max(((temp - 10) / (40 - 10)) * 100, 0), 100); // Scale from 10°C to 40°C
      const tempBar = document.getElementById('temp-bar');
      const tempLabel = document.getElementById('temp-label');
      tempBar.style.width = tempPercent + '%';
      if (temp < 18) tempBar.style.background = '#7F4F24';
      else if (temp > 28) tempBar.style.background = '#582F0E';
      else tempBar.style.background = '#A4AC86';
      tempLabel.textContent = temp.toFixed(1) + '\u00B0C';  // Unicode degree symbol

      // Humidity
      const hum = data.humidity;
      const humPercent = Math.min(Math.max(hum, 0), 100);
      const humBar = document.getElementById('humidity-bar');
      const humLabel = document.getElementById('humidity-label');
      humBar.style.width = humPercent + '%';
      if (hum < 40) humBar.style.background = '#7F4F24';
      else if (hum > 70) humBar.style.background = '#656D4A';
      else humBar.style.background = '#A4AC86';
      humLabel.textContent = hum.toFixed(1) + '%';
    });
}
setInterval(updateData, 2000);
</script>
</head><body>

<h1><i class='fas fa-leaf'></i> Environment Monitor</h1>
<div class='dashboard'>

  <!-- Temperature Card -->
  <div class='card'>
    <div class='card-header'><i class='fas fa-thermometer-half'></i><h2 class='card-title'>Temperature</h2></div>
    <div class='range-labels'>
      <span>10&deg;C</span>
      <span>40&deg;C</span>
    </div>
    <div class='bar-container'>
      <div id='temp-bar' class='bar'><span id='temp-label' class='bar-label'>--</span></div>
    </div>
    <div class='value-label'>Optimal: 18&deg;C - 28'&deg;C</div>
  </div>

  <!-- Humidity Card -->
  <div class='card'>
    <div class='card-header'><i class='fas fa-tint'></i><h2 class='card-title'>Humidity</h2></div>
    <div class='range-labels'>
      <span>0%</span>
      <span>100%</span>
    </div>
    <div class='bar-container'>
      <div id='humidity-bar' class='bar'><span id='humidity-label' class='bar-label'>--</span></div>
    </div>
    <div class='value-label'>Optimal: 40% - 70%</div>
  </div>

</div></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  dht.begin();

  lcd.init();      
  lcd.backlight();

  // Connect to Wi-Fi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  message =  WiFi.localIP().toString();

  // Route for root / web page
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", index_html);
  });

  // Route for getting sensor data
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request){
    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();
    
    // Create JSON response
    String response;
    StaticJsonDocument<200> doc;
    
    if (isnan(temperature) || isnan(humidity)) {
      doc["temperature"] = 0;
      doc["humidity"] = 0;
    } else {
      doc["temperature"] = temperature;
      doc["humidity"] = humidity;
    }
    
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });

  server.begin();
}

void loop() {
  delay(100);
  d_LCD();
}

void d_LCD() {
  lcd.setCursor(0, 0);
  lcd.print(message);

}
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

// Sensor pins
#define DHTPIN 4
#define LIGHTPIN 34
#define BUTTONPIN 15  // Define button pin
#define DHTTYPE DHT11

// Button state variables
bool buttonPressed = false;
bool lastButtonState = false;
unsigned long lastDebounceTime = 0;
unsigned long debounceDelay = 50;
bool forceSensorUpdate = false;



// Sensor reading variables
float lastTemperature = 0;
float lastHumidity = 0;
int lastLight = 0;
unsigned long lastSensorUpdate = 0;
const unsigned long SENSOR_UPDATE_INTERVAL = 2000; // Update sensors every 2 seconds


// Initialize DHT sensor
DHT dht(DHTPIN, DHTTYPE);

// Create AsyncWebServer object on port 80
AsyncWebServer server(80);

// HTML content - same as before but with added light sensor card
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head>
<meta name='viewport' content='width=device-width, initial-scale=1.0'>
<title>Environment Monitor</title>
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
      const tempPercent = Math.min(Math.max(((temp - 10) / (40 - 10)) * 100, 0), 100);
      const tempBar = document.getElementById('temp-bar');
      const tempLabel = document.getElementById('temp-label');
      tempBar.style.width = tempPercent + '%';
      if (temp < 18) tempBar.style.background = '#7F4F24';
      else if (temp > 28) tempBar.style.background = '#582F0E';
      else tempBar.style.background = '#A4AC86';
      tempLabel.textContent = temp.toFixed(1) + '\u00B0C';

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

      // Light Level
      const light = data.light;
      const lightBar = document.getElementById('light-bar');
      const lightLabel = document.getElementById('light-label');
      lightBar.style.width = light + '%';
      lightBar.style.background = '#A4AC86';
      lightLabel.textContent = light.toFixed(1) + '%';
    });
}
setInterval(updateData, 2000);
</script>
</head><body>

<h1><i class='fas fa-leaf'></i> Plant master</h1>
<div class='dashboard'>

  <!-- Light Level Card -->
  <div class='card'>
    <div class='card-header'><i class='fas fa-sun'></i><h2 class='card-title'>Light Level</h2></div>
    <div class='range-labels'>
      <span>0%</span>
      <span>100%</span>
    </div>
    <div class='bar-container'>
      <div id='light-bar' class='bar'><span id='light-label' class='bar-label'>--</span></div>
    </div>
    <div class='value-label'>Dark - Light</div>
  </div>

  <!-- Temperature Card -->
  <div class='card'>
    <div class='card-header'><i class='fas fa-thermometer-half'></i><h2 class='card-title'>Temperature</h2></div>
    <div class='range-labels'>
      <span>10°C</span>
      <span>40°C</span>
    </div>
    <div class='bar-container'>
      <div id='temp-bar' class='bar'><span id='temp-label' class='bar-label'>--</span></div>
    </div>
    <div class='value-label'>Optimal: 18°C - 28°C</div>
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
  
  // Configure button pin
  pinMode(BUTTONPIN, INPUT_PULLUP);
  
  // Configure ADC
  analogSetAttenuation(ADC_11db);
  
  // Connect to Wi-Fi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    lcd.setCursor(0, 0);
        lcd.print("connecting...");
  }
  message = WiFi.localIP().toString();

    // Route for root / web page
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", index_html);
  });

  // Route for getting sensor data
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request){
    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();
    int lightLevel = getLightPercentage();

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
    doc["light"] = lightLevel;

    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.begin();
}

void loop() {
  checkButton();
  updateDisplay();
  delay(100);
}

void checkButton() {
  int reading = digitalRead(BUTTONPIN);
  
  if ((millis() - lastDebounceTime) > debounceDelay) {
    bool newButtonState = (reading == LOW);
    
    if (newButtonState != buttonPressed) {
      buttonPressed = newButtonState;
      if (buttonPressed) {
        // Button pressed - clear display and show IP
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("IP Address:");
        lcd.setCursor(0, 1);
        lcd.print(WiFi.localIP().toString());
      } else {
        // Button released - force sensor update
        forceSensorUpdate = true;
        lcd.clear();
      }
    }
    lastDebounceTime = millis();
  }
}

void updateDisplay() {
  if (!buttonPressed) {
    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();
    int lightLevel = getLightPercentage();
    
    if (!isnan(temperature) && !isnan(humidity) &&
        (forceSensorUpdate || 
         abs(temperature - lastTemperature) >= 0.2 ||
         abs(humidity - lastHumidity) >= 1 ||
         abs(lightLevel - lastLight) >= 2 ||
         lastTemperature == 0)) {  
      
      // First row: Temperature and Humidity
      lcd.setCursor(0, 0);
      lcd.print("                ");  // Clear line
      lcd.setCursor(0, 0);
      lcd.print(temperature, 1);
      lcd.print("C ");
      lcd.print(humidity, 1);
      lcd.print("%");
      
      // Second row: Light level
      lcd.setCursor(0, 1);
      lcd.print("                ");  // Clear line
      lcd.setCursor(0, 1);
      lcd.print("Light: ");
      lcd.print(lightLevel);
      lcd.print("%");
      
      // Update last known values
      lastTemperature = temperature;
      lastHumidity = humidity;
      lastLight = lightLevel;
      forceSensorUpdate = false;
    }
  }
}

int getLightPercentage() {
  int rawValue = analogRead(LIGHTPIN);
  return map(rawValue, 4095, 0, 0, 100);
}
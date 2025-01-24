#include <WiFi.h>
#include <DHT.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <LiquidCrystal_I2C.h>

#define DHTPIN 4
#define LIGHTPIN 34
#define SOILMOISTUREPIN 39
#define BUTTONPIN 15
#define DHTTYPE DHT11

byte lightChar[8] = {
  0b00100,
  0b10101,
  0b01110,
  0b11111,
  0b01110,
  0b10101,
  0b00100,
  0b00000
};

// Classic thermometer icon
byte tempChar[8] = {
  0b00100,
  0b01010,
  0b01010,
  0b01010,
  0b01110,
  0b11111,
  0b11111,
  0b01110
};

byte humidityChar[8] = {
  0b00100,
  0b00100,
  0b01010,
  0b01010,
  0b10001,
  0b10001,
  0b01110,
  0b00000
};

byte soilChar[8] = {
  B00100,
  B00100,
  B01110,
  B01110,
  B11111,
  B11111,
  B11111,
  B01110
};

byte degreesChar[8] = {
  0b00110,
  0b01001,
  0b01001,
  0b00110,
  0b00000,
  0b00000,
  0b00000,
  0b00000
};

byte verticalLineChar[8] = {
  0b00100,
  0b00100,
  0b00100,
  0b00100,
  0b00100,
  0b00100,
  0b00100,
  0b00100
};

LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHTPIN, DHTTYPE);

// WiFi credentials
const char* ssid = "Internet AP";
const char* password = "123456789";

// Updated HTML to include soil moisture
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head>
<meta name='viewport' content='width=device-width, initial-scale=1.0'>
<title>Plant Environment Monitor</title>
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

      // Soil Moisture
      const soil = data.soilMoisture;
      const soilBar = document.getElementById('soil-bar');
      const soilLabel = document.getElementById('soil-label');
      soilBar.style.width = soil + '%';
      if (soil < 30) soilBar.style.background = '#7F4F24';
      else if (soil > 70) soilBar.style.background = '#582F0E';
      else soilBar.style.background = '#A4AC86';
      soilLabel.textContent = soil.toFixed(1) + '%';
    });
}
setInterval(updateData, 2000);
</script>
</head><body>
<h1><i class='fas fa-leaf'></i> Plant Master</h1>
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

  <!-- Soil Moisture Card -->
  <div class='card'>
    <div class='card-header'><i class='fas fa-tint'></i><h2 class='card-title'>Soil Moisture</h2></div>
    <div class='range-labels'>
      <span>0%</span>
      <span>100%</span>
    </div>
    <div class='bar-container'>
      <div id='soil-bar' class='bar'><span id='soil-label' class='bar-label'>--</span></div>
    </div>
    <div class='value-label'>Optimal: 30% - 70%</div>
  </div>
</div></body></html>
)rawliteral";

AsyncWebServer server(80);

// Global variables for sensor states
float lastTemperature = 0;
float lastHumidity = 0;
int lastLight = 0;
int lastSoilMoisture = 0;
bool buttonPressed = false;
bool forceSensorUpdate = false;
unsigned long lastDebounceTime = 0;
unsigned long debounceDelay = 50;

int getLightPercentage() {
  int rawValue = analogRead(LIGHTPIN);
  return map(rawValue, 4095, 0, 0, 100);
}

int getSoilMoisturePercentage() {
  int rawValue = analogRead(SOILMOISTUREPIN);
  // Calibrate these values based on your specific sensor
  // Example mapping: adjust min and max values according to your sensor's dry and wet readings
  return map(rawValue, 0, 4095, 0, 100);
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

void checkPlantHealth() {
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  int lightLevel = getLightPercentage();
  int soilMoisture = getSoilMoisturePercentage();

  bool isHealthy = true;

  // Check conditions
  if (temperature < 18.0 || temperature > 28.0) isHealthy = false;
  if (humidity < 40.0 || humidity > 70.0) isHealthy = false;
  if (lightLevel < 40) isHealthy = false;
  if (soilMoisture < 30 || soilMoisture > 70) isHealthy = false;

}
/*  // LED Indication
  if (!isHealthy) {
    static unsigned long lastBlinkTime = 0;
    static bool ledState = false;
    unsigned long currentTime = millis();

    if (currentTime - lastBlinkTime >= 500) {
      ledState = !ledState;
      digitalWrite(LEDPIN, ledState);
      lastBlinkTime = currentTime;
    }
  } else {
    digitalWrite(LEDPIN, LOW);
  }
}
*/
void setup() {
  Serial.begin(115200);
  
  pinMode(BUTTONPIN, INPUT_PULLUP);
  pinMode(SOILMOISTUREPIN, INPUT);
  
  dht.begin();
  lcd.init();      
  lcd.backlight();
  
  // Configure ADC
  analogSetAttenuation(ADC_11db);
  
  // WiFi Connection
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    lcd.setCursor(0, 0);
    lcd.print("connecting...");
  }

  // Web Server Routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", index_html);
  });

  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request){
    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();
    int lightLevel = getLightPercentage();
    int soilMoisture = getSoilMoisturePercentage();

    String response;
    StaticJsonDocument<250> doc;

    doc["temperature"] = isnan(temperature) ? 0 : temperature;
    doc["humidity"] = isnan(humidity) ? 0 : humidity;
    doc["light"] = lightLevel;
    doc["soilMoisture"] = soilMoisture;

    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.begin();

  lcd.createChar(0, tempChar);
  lcd.createChar(1, humidityChar);
  lcd.createChar(2, lightChar);
  lcd.createChar(3, soilChar);
  lcd.createChar(4, degreesChar); 
  lcd.createChar(5, verticalLineChar);
}

void updateDisplay() {
  if (!buttonPressed) {
    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();
    int lightLevel = getLightPercentage();
    int soilMoisture = getSoilMoisturePercentage();
    
    if (!isnan(temperature) && 
        (forceSensorUpdate || 
         abs(temperature - lastTemperature) >= 0.2 ||
         abs(humidity - lastHumidity) >= 1 ||
         abs(lightLevel - lastLight) >= 2 ||
         abs(soilMoisture - lastSoilMoisture) >= 3 ||
         lastTemperature == 0)) {  
      
      // First row: Temperature and Humidity with custom characters
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.write(byte(0));  // Temperature custom character
      lcd.print(temperature, 1);
      lcd.write(byte(4));  // Degrees symbol
      lcd.print("C");
      lcd.write(byte(5));
      lcd.setCursor(8, 0);
      lcd.write(byte(1));  // Humidity custom character
      lcd.print(humidity, 1);
      lcd.print("% A");
      
      // Second row: Light and Soil Moisture with custom characters
      lcd.setCursor(0, 1);
      lcd.write(byte(2));  // Light custom character
      lcd.print(lightLevel);
      lcd.print("%");
      lcd.setCursor(7, 1);
      lcd.write(byte(5));
      lcd.setCursor(8, 1);
      lcd.write(byte(3));  // Soil Moisture custom character
      lcd.print(soilMoisture);
      lcd.print("% ");
      lcd.setCursor(15, 1);
      lcd.print("S");
      
      // Update last known values
      lastTemperature = temperature;
      lastHumidity = humidity;
      lastLight = lightLevel;
      lastSoilMoisture = soilMoisture;
      forceSensorUpdate = false;
    }
  }
}

void loop() {
  checkButton();
  checkPlantHealth();
  updateDisplay();
  delay(100);
}
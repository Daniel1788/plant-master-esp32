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
#define RELAYPIN 16

const char* WIFI_SSID = "Internet AP";
const char* WIFI_PASSWORD = "123456789";

class PlantMonitor {
private:
    DHT dht;
    LiquidCrystal_I2C lcd;
    AsyncWebServer server;

    bool relayState = false;

    struct SensorData {
        float temperature = 0;
        float humidity = 0;
        int lightLevel = 0;
        int soilMoisture = 0;
    };

    SensorData currentData;
    unsigned long lastUpdateTime = 0;
    const unsigned long UPDATE_INTERVAL = 2000;
    bool isWiFiConnected = false;
    bool isButtonPressed = false;

    // Custom LCD Characters (previous definition)
    byte customChars[6][8] = {
        {0b00100, 0b01010, 0b01010, 0b01010, 0b01110, 0b11111, 0b11111, 0b01110},  // Temp
        {0b00100, 0b00100, 0b01010, 0b01010, 0b10001, 0b10001, 0b01110, 0b00000},  // Humidity
        {0b00100, 0b10101, 0b01110, 0b11111, 0b01110, 0b10101, 0b00100, 0b00000},  // Light
        {0b00100, 0b00100, 0b01110, 0b01110, 0b11111, 0b11111, 0b11111, 0b01110},  // Soil
        {0b00110, 0b01001, 0b01001, 0b00110, 0b00000, 0b00000, 0b00000, 0b00000},  // Degrees
        {0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100}   // Vertical Line
    };

    // HTML Content (previous definition)
    const char* htmlContent = R"rawliteral(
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
      <span>10C</span>
      <span>40C</span>
    </div>
    <div class='bar-container'>
      <div id='temp-bar' class='bar'><span id='temp-label' class='bar-label'>--</span></div>
    </div>
    <div class='value-label'>Optimal: 18C - 28C</div>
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

    void checkAndControlRelay() {
        // Control relay if soil moisture is below 35%
        if (currentData.soilMoisture < 35) {
            digitalWrite(RELAYPIN, HIGH);  // Turn relay ON
            relayState = true;
        } else {
            digitalWrite(RELAYPIN, LOW);   // Turn relay OFF
            relayState = false;
        }
    }

public:
    PlantMonitor() : 
        dht(DHTPIN, DHTTYPE), 
        lcd(0x27, 16, 2), 
        server(80) {}

    void begin() {
        Serial.begin(115200);
        pinMode(BUTTONPIN, INPUT_PULLUP);
        pinMode(SOILMOISTUREPIN, INPUT);

        pinMode(RELAYPIN, OUTPUT);  // Set relay pin as output
        digitalWrite(RELAYPIN, LOW);  // Ensure relay starts in OFF state
        
        dht.begin();
        lcd.init();      
        lcd.backlight();
        
        analogSetAttenuation(ADC_11db);
        
        for (int i = 0; i < 6; i++) {
            lcd.createChar(i, customChars[i]);
        }

        setupWiFi();
        setupWebServer();
        
        updateSensorData();
        updateDisplay();
    }

    void update() {
        // Check button state
        int buttonReading = digitalRead(BUTTONPIN);
        
        if (buttonReading == LOW) {
            // Button is pressed
            if (!isButtonPressed) {
                isButtonPressed = true;
                showIPAddress();
            }
        } else {
            // Button is released
            if (isButtonPressed) {
                isButtonPressed = false;
                updateSensorData();
                updateDisplay();
            }
        }

        // Periodic sensor update when button is not pressed
        if (!isButtonPressed && millis() - lastUpdateTime >= UPDATE_INTERVAL) {
            updateSensorData();
            updateDisplay();
            checkAndControlRelay();
            lastUpdateTime = millis();
        }

    }

private:
    void setupWiFi() {
        lcd.clear();
        lcd.print("Connecting WiFi");
        
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        while (WiFi.status() != WL_CONNECTED) {
            delay(500);
            Serial.print(".");
            lcd.setCursor(0, 1);
            lcd.print(".");
        }
        
        isWiFiConnected = true;
        Serial.println("\nWiFi Connected");
    }

    void setupWebServer() {
        server.on("/", HTTP_GET, [this](AsyncWebServerRequest *request) {
            request->send_P(200, "text/html", htmlContent);
        });

        server.on("/data", HTTP_GET, [this](AsyncWebServerRequest *request) {
            String jsonResponse = generateJSONData();
            request->send(200, "application/json", jsonResponse);
        });
        
        server.begin();
    }

    void updateSensorData() {
        currentData.temperature = dht.readTemperature();
        currentData.humidity = dht.readHumidity();
        currentData.lightLevel = getLightPercentage();
        currentData.soilMoisture = getSoilMoisturePercentage();
    }

    void updateDisplay() {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.write(byte(0));  // Temperature custom character
        lcd.print(currentData.temperature, 1);
        lcd.write(byte(4));  // Degrees symbol
        lcd.print("C");
        lcd.write(byte(5));
        lcd.setCursor(8, 0);
        lcd.write(byte(1));  // Humidity custom character
        lcd.print(currentData.humidity, 1);
        lcd.print("% A");
        
        // Second row: Light and Soil Moisture with custom characters
        lcd.setCursor(0, 1);
        lcd.write(byte(2));  // Light custom character
        lcd.print(currentData.lightLevel);
        lcd.print("%");
        lcd.setCursor(7, 1);
        lcd.write(byte(5));
        lcd.setCursor(8, 1);
        lcd.write(byte(3));  // Soil Moisture custom character
        lcd.print(currentData.soilMoisture);
        lcd.print("% ");
        lcd.setCursor(15, 1);
        lcd.print("S");

    }

    void showIPAddress() {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("IP Address:");
        lcd.setCursor(0, 1);
        lcd.print(WiFi.localIP().toString());
    }

    int getLightPercentage() {
        int rawValue = analogRead(LIGHTPIN);
        return map(rawValue, 4095, 0, 0, 100);
    }

    int getSoilMoisturePercentage() {
        int rawValue = analogRead(SOILMOISTUREPIN);
        return map(rawValue, 0, 4095, 0, 100);
    }

    String generateJSONData() {
        String response;
        StaticJsonDocument<250> doc;

        doc["temperature"] = isnan(currentData.temperature) ? 0 : currentData.temperature;
        doc["humidity"] = isnan(currentData.humidity) ? 0 : currentData.humidity;
        doc["light"] = currentData.lightLevel;
        doc["soilMoisture"] = currentData.soilMoisture;
        doc["relayState"] = relayState;

        serializeJson(doc, response);
        return response;
    }
};

PlantMonitor monitor;

void setup() {
    monitor.begin();
}

void loop() {
    monitor.update();
    delay(100);
}
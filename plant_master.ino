#include <ESPmDNS.h>
#include "thingProperties.h"
#include <WiFi.h>
#include <DHT.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <LiquidCrystal_I2C.h>

#define DHTPIN 4 // y
#define LIGHTPIN 34 // y
#define SOILMOISTUREPIN 39 // m
#define BUTTONPIN 15 
#define DHTTYPE DHT11
#define RELAYPIN 5
#define BUZZER_PIN 13

// RGB LED pins
#define RED_PIN 12
#define GREEN_PIN 14
#define BLUE_PIN 27

// Thresholds
#define TEMP_MIN 18.0
#define TEMP_MAX 30.0
#define DISTANCE_THRESHOLD 10.0  // Distance threshold in cm
#define MOISTURE_THRESHOLD 20    // Moisture threshold percentage

// Ultrasonic sensor pins
#define TRIG_PIN 32  // Trigger pin
#define ECHO_PIN 33  // Echo pin

const char* WIFI_SSID = "Internet AP";
const char* WIFI_PASSWORD = "123456789";
const char* hostname = "plant-master";

class PlantMonitor {
private:
    DHT dht;
    LiquidCrystal_I2C lcd;
    AsyncWebServer server;

    bool relayState = false;
    bool buzzerState = false;
    unsigned long lastBuzzerToggle = 0;
    const unsigned long BUZZER_TOGGLE_INTERVAL = 10000; // Toggle buzzer every 10 second

    struct SensorData {
        float temperature = 0;
        float humidity = 0;
        int lightLevel = 0;
        int soilMoisture = 0;
        float distance = 0;
    };

    SensorData currentData;
    unsigned long lastUpdateTime = 0;
    unsigned long lastCloudUpdateTime = 0;
    const unsigned long UPDATE_INTERVAL = 2000;
    const unsigned long CLOUD_UPDATE_INTERVAL = 500;
    bool isWiFiConnected = false;
    bool isButtonPressed = false;

    // Custom LCD Characters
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

      // Update distance value
      const distance = data.distance;
      document.getElementById('distance-value').textContent = distance.toFixed(1) + ' cm';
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

  <!-- Distance Card -->
        <div class='card'>
            <div class='card-header'>
                <i class='fas fa-ruler'></i>
                <h2 class='card-title'>Distance</h2>
            </div>
            <div class='value-content'>
                <span id='distance-value'>-- cm</span>
            </div>
        </div>
</div></body></html>
    )rawliteral";

    void checkAndControlRelay() {
        // Control relay if soil moisture is below 35%
        if (currentData.soilMoisture < 35) {
            digitalWrite(RELAYPIN, LOW);  // Turn relay ON
            relayState = true;
        } else {
            digitalWrite(RELAYPIN, HIGH);   // Turn relay OFF
            relayState = false;
        }
        
        // Update relay state in IoT Cloud
        pumpState = relayState;
    }

    void checkAndControlBuzzer() {
        // Check if conditions are met for buzzer activation
        if (/*currentData.distance > DISTANCE_THRESHOLD && */
            currentData.soilMoisture < 70) {
            
             // Toggle buzzer state every BUZZER_TOGGLE_INTERVAL milliseconds
            if (millis() - lastBuzzerToggle >= BUZZER_TOGGLE_INTERVAL) {
                buzzerState = !buzzerState;
                if (buzzerState) {
                    tone(BUZZER_PIN, 2000, 1000); // Play 1kHz tone
                } else {
                    noTone(BUZZER_PIN); // Stop tone
                }
                lastBuzzerToggle = millis();
            }
        } else {
            // Conditions not met, ensure buzzer is off
            noTone(BUZZER_PIN);
            buzzerState = false;
        }

    }

    float measureDistance() {
        // Clear the trigger pin
        digitalWrite(TRIG_PIN, LOW);
        delayMicroseconds(2);
        
        // Send trigger pulse
        digitalWrite(TRIG_PIN, HIGH);
        delayMicroseconds(10);
        digitalWrite(TRIG_PIN, LOW);
        
        // Measure the response
        long duration = pulseIn(ECHO_PIN, HIGH);
        
        // Calculate distance in centimeters
        // Speed of sound = 343 m/s = 34300 cm/s
        // Distance = (Time × Speed) ÷ 2
        // Distance in cm = (duration × 0.0343) ÷ 2
        float distance = (duration * 0.0343) / 2;
        
        return distance;
    }

    void updateRGBLED() {
        if (currentData.temperature < TEMP_MIN) {
            // Too cold - Blue
            digitalWrite(RED_PIN, LOW);
            digitalWrite(GREEN_PIN, LOW);
            digitalWrite(BLUE_PIN, HIGH);
        } else if (currentData.temperature > TEMP_MAX) {
            // Too hot - Red
            digitalWrite(RED_PIN, HIGH);
            digitalWrite(GREEN_PIN, LOW);
            digitalWrite(BLUE_PIN, LOW);
        } else {
            // Just right - Green
            digitalWrite(RED_PIN, LOW);
            digitalWrite(GREEN_PIN, HIGH);
            digitalWrite(BLUE_PIN, LOW);
        }
    }


    void updateCloudData() {
        // Update IoT Cloud variables
        temperatura = currentData.temperature;
        umaer = currentData.humidity;
        luminozitate = currentData.lightLevel;
        umsol = currentData.soilMoisture;
        pumpState = relayState;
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


        // Initialize RGB LED pins
        pinMode(RED_PIN, OUTPUT);
        pinMode(GREEN_PIN, OUTPUT);
        pinMode(BLUE_PIN, OUTPUT);
        
        // Initially turn off all LED colors
        digitalWrite(RED_PIN, LOW);
        digitalWrite(GREEN_PIN, LOW);
        digitalWrite(BLUE_PIN, LOW);

        // Initialize ultrasonic sensor pins
        pinMode(TRIG_PIN, OUTPUT);
        pinMode(ECHO_PIN, INPUT);

        // Initialize buzzer pin
        ledcSetup(0, 5000, 8);  // Channel 0, 5000 Hz, 8-bit resolution
        ledcAttachPin(BUZZER_PIN, 0);  // Attach BUZZER_PIN to channel 0
        pinMode(BUZZER_PIN, OUTPUT);

        pinMode(RELAYPIN, OUTPUT);  // Set relay pin as output
        digitalWrite(RELAYPIN, HIGH);  // Ensure relay starts in OFF state

        initProperties();
  
        // Connect to Arduino IoT Cloud
        ArduinoCloud.begin(ArduinoIoTPreferredConnection);
        setDebugMessageLevel(2);
        ArduinoCloud.printDebugInfo();
        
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
        ArduinoCloud.update();
      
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
            updateRGBLED();
            checkAndControlBuzzer();
            lastUpdateTime = millis();
        }

        // Periodic cloud update
        if (millis() - lastCloudUpdateTime >= CLOUD_UPDATE_INTERVAL) {
            updateCloudData();
            lastCloudUpdateTime = millis();
        }

    }

private:
    void setupWiFi() {
        lcd.clear();
        lcd.print("Connecting WiFi");
        
        WiFi.setHostname(hostname);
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

        if (!MDNS.begin("plant-master")) {
          Serial.println("Error setting up MDNS responder!");
          while (1) {
            delay(1000);
        }
  }
  Serial.println("mDNS responder started");
      
        server.begin();
        MDNS.addService("http", "tcp", 80);
    }

    void updateSensorData() {
        currentData.temperature = dht.readTemperature();
        currentData.humidity = dht.readHumidity();
        currentData.lightLevel = getLightPercentage();
        currentData.soilMoisture = getSoilMoisturePercentage();
        currentData.distance = measureDistance();

      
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
      Serial.println(currentData.distance);
      Serial.println("\n");
      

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

    /*int getSoilMoisturePercentage() {
        int rawValue = analogRead(SOILMOISTUREPIN);
        return map(rawValue, 0, 4095, 0, 100);
    }*/


    int getSoilMoisturePercentage() {
        int rawValue = analogRead(SOILMOISTUREPIN);
        return map(rawValue, 4095, 0, 0, 100);
      } //pentru senzorul nou

    String generateJSONData() {
        String response;
        StaticJsonDocument<250> doc;

        doc["temperature"] = isnan(currentData.temperature) ? 0 : currentData.temperature;
        doc["humidity"] = isnan(currentData.humidity) ? 0 : currentData.humidity;
        doc["light"] = currentData.lightLevel;
        doc["soilMoisture"] = currentData.soilMoisture;
        doc["relayState"] = relayState;
        doc["distance"] = currentData.distance;
        doc["buzzerState"] = buzzerState;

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

void onPumpStateChange() {
    // Handle manual pump control from the cloud
    digitalWrite(RELAYPIN, pumpState);
}

// Copyright 2025 Espressif Systems (Shanghai) PTE LTD
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at

//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <Matter.h>
#if !CONFIG_ENABLE_CHIPOBLE
#include <WiFi.h>
#endif

#include <MHZ19_uart.h>
#include <DHT.h>

const uint8_t DHT_PIN = 25;
const uint8_t MHZ19E_RX = 26;
const uint8_t MHZ19E_TX = 27;

DHT dht(DHT_PIN, DHT22);

MHZ19_uart mhz19;

MatterTemperatureSensor MatterTemp;
MatterHumiditySensor MatterHum;
MatterHumiditySensor MatterCO2;

uint32_t button_time_stamp = 0;
bool button_state = false;
const uint32_t decommissioningTimeout = 5000;

float getTemperature() {
  float temp = dht.readTemperature();
  if (isnan(temp)) {
    return 0.0;
  }
  return temp;
}

float getHumidity() {
  float hum = dht.readHumidity();
  if (isnan(hum)) {
    return 0.0;
  }
  return hum;
}

float getCO2() {
  int co2ppm = mhz19.getCO2PPM();
  return (float)co2ppm;
}

void setup() {
  Serial.begin(115200);
  mhz19.begin(MHZ19E_RX, MHZ19E_TX);
  mhz19.setAutoCalibration(false);
  dht.begin();

  Serial.println("MH-Z19 is warming up now.");
  delay(10 * 1000);

#if !CONFIG_ENABLE_CHIPOBLE
  const char *ssid = "ssid";
  const char *password = "password";
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  Serial.println("Wifi connected");
#endif

  MatterTemp.begin(20.00);
  MatterHum.begin(50.00);
  MatterCO2.begin(4.0);

  Matter.begin();

  Serial.println("=== Matter QR ===");
  Serial.printf("Manual pairing code: %s\n",
      Matter.getManualPairingCode().c_str());
  Serial.printf("QR code URL: %s\n",
      Matter.getOnboardingQRCodeUrl().c_str());
}

void loop() {
  static uint32_t timeCounter = 0;

  if (!(timeCounter++ % 10)) {
    float temp = getTemperature();
    float hum = getHumidity();
    float co2 = getCO2();

    Serial.printf("Temperature: %.02fC, Humidity: %.02f%%, CO2: %.0fppm\r\n", temp, hum, co2);

    MatterTemp.setTemperature(temp);
    MatterHum.setHumidity(hum);
    MatterCO2.setHumidity(co2/100.0);
  }

  delay(500);
}

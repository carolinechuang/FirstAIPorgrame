// 溫控系統 v1 — DHT11 讀值測試
//
// 接線（Arduino Uno R3）：
//   DHT11 VCC  -> 5V
//   DHT11 DATA -> D2
//   DHT11 GND  -> GND
//
// 行為：每 2 秒從 DHT11 讀一次溫度與濕度，印到 Serial Monitor。

#include <Arduino.h>
#include <DHT.h>

const uint8_t DHT_PIN = 2;
const uint8_t DHT_MODEL = DHT11;

DHT dht(DHT_PIN, DHT_MODEL);

void setup() {
  Serial.begin(9600);
  Serial.println(F("Thermostat v1 - DHT11 read test"));
  dht.begin();
}

void loop() {
  // DHT11 取樣上限約 1 Hz，間隔 2 秒最安全
  delay(2000);

  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  // DHT 偶爾會吐 NaN（壞讀），跳過這一輪、不要當真
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println(F("Read failed - check wiring"));
    return;
  }

  Serial.print(F("Temp: "));
  Serial.print(temperature);
  Serial.print(F(" C   Humidity: "));
  Serial.print(humidity);
  Serial.println(F(" %"));
}

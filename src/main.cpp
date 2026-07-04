// 溫控系統 v3+IR — DHT11 + PWM 風扇 + LCD + 國際牌冷氣 IR
//
// 接線：
//   DHT11 S -> D2, + -> 5V, - -> GND
//   LCD SDA -> A4, SCL -> A5, VCC -> 5V, GND -> GND
//   風扇 LED  -> D9（串 220Ω）
//   冷氣指示 LED -> D8（串 220Ω）
//   IR LED 940nm -> D3（串 100Ω）← 沒有時先不接，D8 LED 當指示用

#include <Arduino.h>
#include <Wire.h>
#include <DHT.h>
#include <LiquidCrystal_I2C.h>
#include <IRremote.hpp>

const uint8_t DHT_PIN        = 2;
const uint8_t DHT_MODEL      = DHT11;
const uint8_t FAN_PIN        = 9;
const uint8_t AC_LED_PIN     = 8;
const uint8_t IR_SEND_PIN    = 3;
const float   TEMP_FAN_START = 25.0;
const float   TEMP_FAN_MAX   = 30.0;
const float   TEMP_AC_ON     = 27.0;
const uint8_t WARMUP_SAMPLES = 5;
const uint8_t LCD_ADDR       = 0x27;

// 國際牌冷氣「開機」IR 原始訊號（38kHz，單位 µs）
const uint16_t AC_ON_RAW[] = {
  3550, 1600,
   550,  300,  550, 1250,  500,  300,  600,  300,
   550,  300,  600,  300,  550,  350,  550,  350,
   550,  300,  550,  300,  600,  300,  550,  350,
   550,  300,  600, 1200,  500,  300,  600,  300,
   600,  250,  650,  250,  600,  300,  600,  250,
   600,  250,  650, 1200,  500, 1250,  500, 1250,
   500,  300,  600,  250,  650, 1200,  500,  250,
   650,  250,  650,  200,  650,  250,  650,  250,
   650,  200,  650,  250,  650,  200,  650,  250,
   650,  200,  700,  200,  650,  250,  650,  250,
   600,  250,  650,  200,  700,  200,  650,  250,
   600,  250,  600,  350,  500,  400,  450,  450,
   450,  450,  450,  400,  450,  450,  450,  400,
   500,  400,  500,  350,  500,  350,  550,  350,
   550,  350,  500, 1250,  500, 1250,  500,  300,
   550,  400,  500,  350,  500,  400,  500,  400,
   450
};
const uint16_t AC_ON_RAW_LEN = sizeof(AC_ON_RAW) / sizeof(AC_ON_RAW[0]);

DHT dht(DHT_PIN, DHT_MODEL);
LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);
uint8_t samples_seen = 0;
bool ac_is_on = false;

uint8_t computeFanLevel(float temp) {
  if (temp <= TEMP_FAN_START) return 0;
  if (temp >= TEMP_FAN_MAX)   return 255;
  float ratio = (temp - TEMP_FAN_START) / (TEMP_FAN_MAX - TEMP_FAN_START);
  return (uint8_t)(ratio * 255);
}

void setup() {
  Serial.begin(9600);
  Serial.println(F("Thermostat v3+IR"));
  pinMode(FAN_PIN, OUTPUT);
  pinMode(AC_LED_PIN, OUTPUT);
  analogWrite(FAN_PIN, 0);
  digitalWrite(AC_LED_PIN, LOW);
  IrSender.begin(IR_SEND_PIN);
  dht.begin();
  lcd.init();
  lcd.backlight();
  lcd.print("Thermostat v3+IR");
  lcd.setCursor(0, 1);
  lcd.print("Warming up...");
}

void loop() {
  delay(2000);
  float t = dht.readTemperature();
  if (isnan(t)) {
    Serial.println(F("Read failed - check wiring"));
    lcd.setCursor(0, 1);
    lcd.print("Sensor error    ");
    return;
  }
  if (samples_seen < WARMUP_SAMPLES) {
    samples_seen++;
    Serial.print(F("Warmup "));
    Serial.print(samples_seen);
    Serial.print(F("/"));
    Serial.println(WARMUP_SAMPLES);
    return;
  }

  lcd.setCursor(0, 0);
  lcd.print("Temp: ");
  lcd.print(t, 1);
  lcd.print((char)223);
  lcd.print("C   ");

  if (t >= TEMP_AC_ON) {
    analogWrite(FAN_PIN, 0);
    digitalWrite(AC_LED_PIN, HIGH);
    if (!ac_is_on) {
      ac_is_on = true;
      IrSender.sendRaw(AC_ON_RAW, AC_ON_RAW_LEN, 38);
      Serial.println(F(">> AC ON signal sent"));
    }
    Serial.print(F("Temp: ")); Serial.print(t);
    Serial.println(F(" C  AC ON"));
    lcd.setCursor(0, 1);
    lcd.print("AC ON  Fan OFF  ");
  } else {
    ac_is_on = false;
    digitalWrite(AC_LED_PIN, LOW);
    uint8_t fan_level = computeFanLevel(t);
    analogWrite(FAN_PIN, fan_level);
    uint8_t pct = (uint16_t)fan_level * 100 / 255;
    Serial.print(F("Temp: ")); Serial.print(t);
    Serial.print(F(" C  Fan: ")); Serial.print(pct); Serial.println(F("%"));
    lcd.setCursor(0, 1);
    lcd.print("Fan :");
    if (pct < 100) lcd.print(' ');
    if (pct < 10)  lcd.print(' ');
    lcd.print(pct);
    lcd.print("% (+_+)     ");
  }
}

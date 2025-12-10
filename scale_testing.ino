#include <U8g2lib.h>
#include <Wire.h>
#include <HX711.h>

// OLED setup for SH1106
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// adjust HX711 pins for my ESP32
const int LOADCELL_DOUT_PIN = 15;
const int LOADCELL_SCK_PIN = 4;

HX711 scale;

float calibration_factor = -415; // adjusted for current

void setup() {
  Serial.begin(115200);
  
  // init OLED
  u8g2.begin();
  
  // init hx711
  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
  scale.set_scale();
  scale.tare();
  
  // show a starting splashscreen
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_ncenB14_tr);
  u8g2.drawStr(10, 35, "Filamanage");
  u8g2.sendBuffer();
  delay(2000);
}

void loop() {
  scale.set_scale(calibration_factor);
  float weight = scale.get_units(5);
  
  // display on OLED
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_ncenB12_tr);
  u8g2.drawStr(30, 20, "Weight:");
  
  u8g2.setFont(u8g2_font_ncenB18_tr);
  char weightStr[15];
  dtostrf(weight, 5, 1, weightStr);
  strcat(weightStr, " g");
  u8g2.drawStr(20, 50, weightStr);
  
  u8g2.sendBuffer();
  
  // print to serial for extra
  Serial.print("Weight: ");
  Serial.print(weight);
  Serial.println(" g");
  
  delay(5);
}
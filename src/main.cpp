#include <Arduino.h>
#include <M5Unified.h>
#include <Adafruit_NeoPixel.h>
#include <ArduinoOTA.h>
#include <WiFi.h>
#include <Wire.h>
#include "rgb_lcd.h"

#define LED_PIN 15      // GPIO pin for M5Go LED bar
#define NUM_LEDS 10     // M5Go has 10 LEDs

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

int current_color = TFT_DARKGREY;
int delay_time = 500;
int batt_lvl;
char title[64];

rgb_lcd lcd;

const char* ssid = "knetX";
const char* password = "koppeltoe";

float round_float( float x );
void led_rainbow();
void display_msg(const char *msg);
void center_cursor( const lgfx::GFXfont *new_font, int new_size, const char* formatted_string );
void blink_leds( uint32_t new_color);
int connect_wifi();

void setup() {
  M5.begin();
  M5.Display.setBrightness(50);
  M5.Display.setTextSize(1);
  M5.Display.setTextColor( TFT_WHITE );
  M5.Display.setFont( &fonts::FreeSansBold18pt7b );
  
  WiFi.mode(WIFI_STA);  // Set WiFi to station mode
  WiFi.begin(ssid, password);
  display_msg("Connecting");
  if( connect_wifi() ) {
      ArduinoOTA.begin();
  }
  else
      display_msg( "No Network" );
  
  strip.begin();
  strip.setBrightness(255);
  strip.clear();
  strip.show();

  lcd.begin(16, 2);
  lcd.setRGB(0, 255, 0);
  M5.Display.clear( TFT_GREEN );
}

void loop() {
  M5.update();
  ArduinoOTA.handle();

  static int colorIndex = 0;
  switch(colorIndex) {
    case 0:
      lcd.setRGB(255, 0, 0);
      M5.Display.clear( TFT_BLUE );
      break;
    case 1:
      lcd.setRGB(0, 0, 255);
        M5.Display.clear( TFT_GREEN );
      break;
    case 2:
      lcd.setRGB(0, 255, 0);
        M5.Display.clear( TFT_YELLOW );
      break;
    case 3:
      lcd.setRGB(255, 255, 0);
        M5.Display.clear( TFT_MAGENTA );
      break;
    case 4:
      lcd.setRGB(255, 0, 255);
        M5.Display.clear( TFT_CYAN );
      break;
    case 5:
      lcd.setRGB(0, 255, 255);
        M5.Display.clear( TFT_RED );
      break;
  }
  colorIndex = (colorIndex + 1) % 6;
  
  int batt_lvl_temp = M5.Power.getBatteryLevel();
  if( batt_lvl_temp > 0 )
    batt_lvl = batt_lvl_temp;
  
  if( M5.Power.isCharging() ) {
    blink_leds( strip.Color(0, 0, 255) );
    delay_time = 250;
  }
  else {
    strip.clear();
    strip.show();
    delay_time = 500;

    if( batt_lvl < 26 ) {
      blink_leds( strip.Color(255, 0, 0) );
      delay_time = 250;
    }
   }
  delay( delay_time );
}

float round_float( float x ) {
  return( (float)((int)( x * 100 + 0.5 )) / 100.0 ); 
}

void led_rainbow() {
  for( int i = 0; i < 65535; i+=128 ) {
    strip.rainbow(i);
    strip.show();
    delay(10);
  }
  strip.clear();
  strip.show();
}

void display_msg(const char *msg) {
    M5.Display.clear();
    M5.Display.setFont( &fonts::FreeSansBold18pt7b );
    M5.Display.setTextSize(1);
    center_cursor( &fonts::FreeSansBold18pt7b, 1, msg );
    M5.Display.printf("%s", msg);
}

void center_cursor( const lgfx::GFXfont *new_font, int new_size, const char* formatted_string ) {
    M5.Display.setFont( new_font );
    M5.Display.setTextSize( new_size );
    int textWidth  = M5.Display.textWidth(  formatted_string );
    int textHeight = M5.Display.fontHeight();
    M5.Display.setCursor( (M5.Display.width() - textWidth) / 2, (M5.Display.height() - textHeight) / 2 );
}

void blink_leds( uint32_t new_color) {
  strip.setBrightness(25);
  strip.fill( new_color, 0, 5 );
  strip.fill( strip.Color(0, 0, 0), 5, 5 );
  strip.show();
  delay(250);
  strip.fill( strip.Color(0, 0, 0), 0, 5 );
  strip.fill( new_color, 5, 5 );
  strip.show();    
}

int connect_wifi() {    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(500);
        attempts++;
    }
    if (WiFi.status() != WL_CONNECTED) {
        display_msg("Failed!");
        return(-1);
    }
    display_msg("Connected!");
    return(1);
}
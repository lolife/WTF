#include <Arduino.h>
#include <M5Unified.h>
//#include <M5UnitUnified.h>
//#include "Unit_Encoder.h"
#include <Adafruit_NeoPixel.h>
#include <ArduinoOTA.h>
//#include <WiFi.h>
#include <Wire.h>
//#include "rgb_lcd.h"

#define LED_PIN 15      // GPIO pin for M5Go LED bar
#define NUM_LEDS 10     // M5Go has 10 LEDs

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

//m5::unit::UnitUnified Units;
//Unit_Encoder unitEncoder;

int current_color = TFT_DARKGREY;
int delay_time = 25;
int batt_lvl;
char tmp_str[64];
float x, y;

//rgb_lcd lcd;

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
  M5.Display.setBrightness(80);
  M5.Display.setTextSize(1);
  M5.Display.setTextColor( TFT_WHITE );
  M5.Display.setFont( &fonts::FreeSansBold18pt7b );
  M5.Display.clear( TFT_SILVER );

  x = random((int)M5.Display.width());
  y = random((int)M5.Display.height());

  // x = (float)M5.Display.width()/2.0;
  // y = (float)M5.Display.height()/2.0;
  M5.Display.drawSpot( (int)x, (int)y, 4.0, TFT_MAROON );
  //Serial.begin(9600);
  //M5.Log.setLogLevel( m5::log_target_t::log_target_serial, ESP_LOG_INFO );
  
}

void loop() {
//  static int count = 0;
  static float spot_size = 10.0;

  //M5.update();

  float x1, y1, z1;
 
  M5.Imu.update();
  M5.Imu.getAccelData( &x1, &y1, &z1 );
  x -= x1;
  y += y1;

  if( x < 0 ) x = (float)M5.Display.width();
  if( x >  (float)M5.Display.width() ) x = 0.0;
  if( y < 0 ) x = (float)M5.Display.height();
  if( y >  (float)M5.Display.height() ) y = 0.0;

  M5.Display.drawSpot( (int)x, (int)y, spot_size, TFT_MAROON );
  spot_size -= 0.05;
  if( spot_size < -1.0 ) {
    spot_size = 10.0;
    x = random((int)M5.Display.width());
    y = random((int)M5.Display.height());
  }

  //sprintf( tmp_str, "%d %d", (int)x, (int)y );
  //display_msg( tmp_str );

 // int x = (int)((float)analogRead(36)*0.078125);
  //M5_LOGI( "x: %d count: %d", x, count );
  // M5.Display.drawSpot( x, count++, (int)(count / 30), TFT_MAROON );
  // if( count == M5.Display.height() ) {
  //   count = 0;
  //   M5.Display.setRotation( rotation++ % 8 );
  //   M5.Display.clear( TFT_SILVER );
  // }
  //sprintf( tmp_str, "%0.0f", (float)analogRead(36)*0.078125 );
  //display_msg( tmp_str );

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

// int connect_wifi() {    
//     int attempts = 0;
//     while (WiFi.status() != WL_CONNECTED && attempts < 20) {
//         delay(500);
//         attempts++;
//     }
//     if (WiFi.status() != WL_CONNECTED) {
//         display_msg("Failed!");
//         return(-1);
//     }
//     display_msg("Connected!");
//     return(1);
// }
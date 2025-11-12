#include <Arduino.h>
#include <M5Unified.h>
//#include <M5UnitUnified.h>
//#include "Unit_Encoder.h"
#include <Adafruit_NeoPixel.h>
#include <ArduinoOTA.h>
//#include <WiFi.h>
#include <Wire.h>
//#include "rgb_lcd.h"
#include <SD.h>

#define LED_PIN 15      // GPIO pin for M5Go LED bar
#define NUM_LEDS 10     // M5Go has 10 LEDs
#define BOUNCE 0.85
#define FRICTION 0.98

// WiFi & NTP Configuration
const char* WIFI_SSID = "knetX";
const char* WIFI_PASSWORD = "koppeltoe";
const char* NTP_SERVER = "pool.ntp.org";
const long GMT_OFFSET_SEC = -21600;  // CST
const int DAYLIGHT_OFFSET_SEC = 3600;

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

//m5::unit::UnitUnified Units;
//Unit_Encoder unitEncoder;

int current_color = TFT_DARKGREY;
int delay_time = 15;
int batt_lvl;
char tmp_str[64];
float x, y;
int w, h;

//rgb_lcd lcd;

float round_float( float x );
void led_rainbow();
void display_msg(const char *msg);
void center_cursor( const lgfx::GFXfont *new_font, int new_size, const char* formatted_string );
void blink_leds( uint32_t new_color);
bool initializeWiFi();

void setup() {
  M5.begin();
  M5.Display.setBrightness(80);
  M5.Display.setTextSize(1);
  M5.Display.setTextColor( TFT_WHITE );
  M5.Display.setFont( &fonts::FreeSansBold18pt7b );

    // Connect WiFi and setup time
    if (initializeWiFi()) {
        ArduinoOTA.begin();
        configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER);
    } else {
        display_msg( "No Network" );
    }

  // if (!SD.begin(4)) {
  //   M5.Display.println("SD Card Mount Failed");
  //   return;
  // }
  // M5.Display.println("SD Card Ready");
  M5.Display.clear( TFT_SILVER );

  w = M5.Display.width();
  h = M5.Display.height();
  x = (float)random(w);
  y = (float)random(h);

  M5.Display.drawSpot( (int)x, (int)y, 4.0, TFT_MAROON );
}

void loop() {
  float spot_size = 10.0;
  static int last_x = -1, last_y = -1;
  ArduinoOTA.handle();

  // Separate velocity from position
  static float vx = 0.0;  // velocity X
  static float vy = 0.0;  // velocity Y
  static float spin = 0.0; 

  float ax, ay, az;
  float gx, gy, gz;

  M5.Imu.update();
  M5.Imu.getAccelData(&ax, &ay, &az);
  M5.Imu.getGyroData(&gx, &gy, &gz);
  
  // Apply acceleration to velocity (not position directly)
  vx -= ax * 3;  // Adjust multiplier for sensitivity
  vy += ay * 3;
  
  // Use gyroscope Z-axis for spin effect
  spin += gz * 0.5;  // Accumulate rotation
  spin *= 0.95;      // Damping on spin
  
  // Spin creates a circular force component
  float spin_force = spin * 0.01;
  vx += sin(millis() * 0.001) * spin_force;
  vy += cos(millis() * 0.001) * spin_force;

  // Apply FRICTION/damping to velocity
  vx *= FRICTION;  // FRICTION coefficient (0.95-0.99)
  vy *= FRICTION;
  
  // Update position with velocity
  x += vx;
  y += vy;
  
  // Bounce off boundaries instead of wrapping
  if (x < spot_size) {
    x = spot_size;
    vx = -vx *BOUNCE;  // Bounce with energy loss
  }
  if (x > (float)w-spot_size) {
    x = (float)w-spot_size;
    vx = -vx *BOUNCE;
  }
  if (y < spot_size) {
    y = spot_size;
    vy = -vy *BOUNCE;
  }
  if (y > (float)h-spot_size) {
    y = (float)h-spot_size;
    vy = -vy *BOUNCE;
  }
  
  // Erase old spot
  if (last_x >= 0) {
    int erase_radius = (int)spot_size + 2;
    M5.Display.fillCircle(last_x, last_y, erase_radius, TFT_SILVER);
  }
  
  // Draw new spot
  M5.Display.drawSpot((int)x, (int)y, spot_size, TFT_MAROON);
  
  last_x = (int)x;
  last_y = (int)y;
 
  delay(delay_time);
}

void display_msg(const char *msg) {
    M5.Display.clear();
    M5.Display.setFont( &fonts::FreeSansBold18pt7b );
    M5.Display.setTextSize(1);
    center_cursor( &fonts::FreeSansBold18pt7b, 1, msg );
    M5.Display.printf("%s", msg);
    delay(1000);
}

void center_cursor( const lgfx::GFXfont *new_font, int new_size, const char* formatted_string ) {
    M5.Display.setFont( new_font );
    M5.Display.setTextSize( new_size );
    int textWidth  = M5.Display.textWidth(  formatted_string );
    int textHeight = M5.Display.fontHeight();
    M5.Display.setCursor( (M5.Display.width() - textWidth) / 2, (M5.Display.height() - textHeight) / 2 );
}

bool initializeWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    
    display_msg("Connecting");
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(1000);
        attempts++;
    }
    
    bool connected = (WiFi.status() == WL_CONNECTED);
    display_msg(connected ? "Connected!" : "Failed!");
    return connected;
}
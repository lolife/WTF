#include <Arduino.h>
#include <M5Unified.h>
//#include <Adafruit_NeoPixel.h>
#include <ArduinoOTA.h>
#include <WiFi.h>

#define NUM_BALLS 12

// Hardware Configuration
#define LED_PIN 15
#define NUM_LEDS 10

// Physics Constants
#define ACCEL_SENSITIVITY 5
#define GYRO_SENSITIVITY 0.1
#define SPIN_DAMPING 0.95
#define SPIN_FORCE_MULTIPLIER 0.01
#define MIN_BOUNCE 0.98
#define MAX_BOUNCE 1.00

// Display Configuration
const int SCREEN_BRIGHTNESS = 100;
const int BACKGROUND_COLOR = TFT_BLACK;
const int BALL_COLOR = TFT_SKYBLUE;
const float MAX_BALL_SIZE = 10.0;
const float MIN_BALL_SIZE = 2.5;
const int UPDATE_DELAY_MS = 10;

// WiFi & NTP Configuration
const char* WIFI_SSID = "knetX";
const char* WIFI_PASSWORD = "koppeltoe";
const char* NTP_SERVER = "pool.ntp.org";
const long GMT_OFFSET_SEC = -21600;  // CST (-6 hours)
const int DAYLIGHT_OFFSET_SEC = 3600;

const float m0 = (MIN_BOUNCE - MAX_BOUNCE)/(MAX_BALL_SIZE-MIN_BALL_SIZE);  // Slope for bounce calculation
const float b0 = MAX_BOUNCE - m0*MIN_BALL_SIZE;

// Global Objects
//Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// Physics State
struct BallState {
    float x, y;           // Position
    float vx, vy;         // Velocity
    float spin;           // Angular velocity
    int lastX, lastY;     // Previous position for erasing
    float size;           // Size of the ball
    int color;          // Color of the ball
    float bounce;        // Bounce coefficient
};

BallState balls[NUM_BALLS];
int screenWidth, screenHeight;

// Function Declarations
bool initializeWiFi();
void displayMessage(const char* msg);
void centerCursor(const lgfx::GFXfont* font, int size, const char* text);
void updatePhysics(BallState& ball);
void handleBoundaryCollisions(BallState& ball);
void renderBall(const BallState& ball);
void initializeBalls();
BallState initializeBall( BallState b );

void setup() {
    M5.begin();
    M5.Display.setBrightness(SCREEN_BRIGHTNESS);

    // Setup display
    M5.Display.clear(BACKGROUND_COLOR);
    screenWidth = M5.Display.width();
    screenHeight = M5.Display.height();

    initializeBalls();
}
 
void loop() {
    static int curr_balls = 1;
    static unsigned long lastLog = 0;
    //ArduinoOTA.handle();

    // Update physics simulation and render
    for( int i = 0; i < curr_balls; i++ ) {
        updatePhysics(balls[i]);
        handleBoundaryCollisions(balls[i]);
        renderBall(balls[i]);
    }

    if (millis() - lastLog > 500) {
        
        if( curr_balls > NUM_BALLS )  {
            curr_balls = NUM_BALLS;
            // curr_balls = 1;
            // initializeBalls();
            // M5.Display.clear(BACKGROUND_COLOR);
        }
        else
            curr_balls++;
        lastLog = millis();
    }
    delay(UPDATE_DELAY_MS);
}

void updatePhysics(BallState& ball) {
    float ax, ay, az;
    float gx, gy, gz;
    float force_scale_factor = sqrt(ball.size);

    // Read sensor data
    M5.Imu.update();
    M5.Imu.getAccelData(&ax, &ay, &az);
    M5.Imu.getGyroData(&gx, &gy, &gz); 
    
    // Apply acceleration from tilt (gravity effect)
    ball.vx -= ax * ACCEL_SENSITIVITY/force_scale_factor;
    ball.vy += ay * ACCEL_SENSITIVITY/force_scale_factor;
    
    // Apply gyroscope for spin effect
    ball.spin += gz * GYRO_SENSITIVITY;
    ball.spin *= SPIN_DAMPING;
    
    // Spin creates a circular force component (Magnus effect)
    float spinForce = ball.spin * SPIN_FORCE_MULTIPLIER;
    ball.vx += sin(millis() * 0.001) * spinForce / force_scale_factor;
    ball.vy += cos(millis() * 0.001) * spinForce / force_scale_factor;

    // Apply friction/air resistance
    ball.vx *= ball.bounce;
    ball.vy *= ball.bounce;
    
    // Update position
    ball.x += ball.vx;
    ball.y += ball.vy;
}

void handleBoundaryCollisions(BallState& ball) {
    // Left boundary
    if (ball.x <ball.size) {
        ball.x =ball.size;
        ball.vx = -ball.vx * ball.bounce;
    }
    
    // Right boundary
    if (ball.x > screenWidth -ball.size) {
        ball.x = screenWidth -ball.size;
        ball.vx = -ball.vx * ball.bounce;
    }
    
    // Top boundary
    if (ball.y <ball.size) {
        ball.y =ball.size;
        ball.vy = -ball.vy * ball.bounce;
    }
    
    // Bottom boundary
    if (ball.y > screenHeight -ball.size) {
        ball.y = screenHeight -ball.size;
        ball.vy = -ball.vy * ball.bounce;
    }
}

void renderBall(const BallState& ball) {
    // Erase previous position
    if (ball.lastX >= 0) {
        int eraseRadius = ball.size + 1;
        M5.Display.fillCircle(ball.lastX, ball.lastY, eraseRadius, BACKGROUND_COLOR);
    }
    
    // Draw new position
    M5.Display.drawSpot((int)ball.x, (int)ball.y, ball.size, ball.color);
    
    // Update last position (modify through struct reference)
    const_cast<BallState&>(ball).lastX = (int)ball.x;
    const_cast<BallState&>(ball).lastY = (int)ball.y;
}

bool initializeWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    
    displayMessage("Connecting");
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(1000);
        attempts++;
    }
    
    bool connected = (WiFi.status() == WL_CONNECTED);
    displayMessage(connected ? "Connected!" : "Failed!");
    return connected;
}

void displayMessage(const char* msg) {
    M5.Display.clear();
    M5.Display.setFont(&fonts::FreeSansBold18pt7b);
    M5.Display.setTextSize(1);
    centerCursor(&fonts::FreeSansBold18pt7b, 1, msg);
    M5.Display.printf("%s", msg);
    delay(1000);
}

void centerCursor(const lgfx::GFXfont* font, int size, const char* text) {
    M5.Display.setFont(font);
    M5.Display.setTextSize(size);
    int textWidth = M5.Display.textWidth(text);
    int textHeight = M5.Display.fontHeight();
    M5.Display.setCursor((M5.Display.width() - textWidth) / 2, 
                        (M5.Display.height() - textHeight) / 2);
}

void initializeBalls() {
    randomSeed( analogRead(0) );
    for( int i = 0; i < NUM_BALLS; i++ ) {
        balls[i] = initializeBall( balls[i] );
    }
}

BallState initializeBall(BallState b) {
  b = {0, 0, 0, 0, 0, -1, -1};
  b.x = (float)random(screenWidth);
  b.y = (float)random(screenHeight);
  b.vx = (float)random(40.0) - 20.0;
  b.vy = (float)random(40.0) - 20.0;
  b.size = (float)random( MIN_BALL_SIZE, MAX_BALL_SIZE/2.5 );  // Size between MIN_BALL_SIZE and MAX_BALL_SIZE^1/2
  b.size *= b.size;  // Square the size for distribution skewed towards smaller sizes

  b.bounce = (m0 * b.size) + b0;  // Larger balls bounce less
  
  // Random shade of blue: R=0-50, G=0-100, B=150-255
  int r = random(64);      // Low red
  int g = random(128);     // Low to medium green
  int b_val = random(128, 256);  // High blue
  b.color = M5.Display.color565(r, g, b_val);
  
  return(b);
}
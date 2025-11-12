#include <Arduino.h>
#include <M5Unified.h>
#include <Adafruit_NeoPixel.h>
#include <ArduinoOTA.h>
#include <WiFi.h>

// Hardware Configuration
#define LED_PIN 15
#define NUM_LEDS 10

// Physics Constants
#define BOUNCE_COEFFICIENT 0.85
#define FRICTION_COEFFICIENT 0.98
#define ACCEL_SENSITIVITY 3.0
#define GYRO_SENSITIVITY 0.5
#define SPIN_DAMPING 0.95
#define SPIN_FORCE_MULTIPLIER 0.01

// Display Configuration
const int SCREEN_BRIGHTNESS = 80;
const int BACKGROUND_COLOR = TFT_SILVER;
const int BALL_COLOR = TFT_MAROON;
const float BALL_SIZE = 10.0;
const int UPDATE_DELAY_MS = 15;

// WiFi & NTP Configuration
const char* WIFI_SSID = "knetX";
const char* WIFI_PASSWORD = "koppeltoe";
const char* NTP_SERVER = "pool.ntp.org";
const long GMT_OFFSET_SEC = -21600;  // CST (-6 hours)
const int DAYLIGHT_OFFSET_SEC = 3600;

// Global Objects
Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// Physics State
struct BallState {
    float x, y;           // Position
    float vx, vy;         // Velocity
    float spin;           // Angular velocity
    int lastX, lastY;     // Previous position for erasing
};

BallState ball;
int screenWidth, screenHeight;

// Function Declarations
bool initializeWiFi();
void displayMessage(const char* msg);
void centerCursor(const lgfx::GFXfont* font, int size, const char* text);
void updatePhysics(BallState& ball);
void handleBoundaryCollisions(BallState& ball);
void renderBall(const BallState& ball);
BallState initializeBall( BallState b );

void setup() {
    M5.begin();
    M5.Display.setBrightness(SCREEN_BRIGHTNESS);
    M5.Display.setTextSize(1);
    M5.Display.setTextColor(TFT_WHITE);
    M5.Display.setFont(&fonts::FreeSansBold18pt7b);

    // Initialize WiFi and OTA
    if (initializeWiFi()) {
        ArduinoOTA.begin();
        configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER);
    } else {
        displayMessage("No Network");
    }

    // Setup display
    M5.Display.clear(BACKGROUND_COLOR);
    screenWidth = M5.Display.width();
    screenHeight = M5.Display.height();

    ball = initializeBall( ball );
    renderBall( ball );
}
 
void loop() {
    ArduinoOTA.handle();

    // Update physics simulation
    updatePhysics(ball);
    
    // Handle boundary collisions
    handleBoundaryCollisions(ball);
    
    // Render the ball
    renderBall(ball);
    
    delay(UPDATE_DELAY_MS);
}

void updatePhysics(BallState& ball) {
    float ax, ay, az;
    float gx, gy, gz;

    // Read sensor data
    M5.Imu.update();
    M5.Imu.getAccelData(&ax, &ay, &az);
    M5.Imu.getGyroData(&gx, &gy, &gz);
    
    // Apply acceleration from tilt (gravity effect)
    ball.vx -= ax * ACCEL_SENSITIVITY;
    ball.vy += ay * ACCEL_SENSITIVITY;
    
    // Apply gyroscope for spin effect
    ball.spin += gz * GYRO_SENSITIVITY;
    ball.spin *= SPIN_DAMPING;
    
    // Spin creates a circular force component (Magnus effect)
    float spinForce = ball.spin * SPIN_FORCE_MULTIPLIER;
    ball.vx += sin(millis() * 0.001) * spinForce;
    ball.vy += cos(millis() * 0.001) * spinForce;

    // Apply friction/air resistance
    ball.vx *= FRICTION_COEFFICIENT;
    ball.vy *= FRICTION_COEFFICIENT;
    
    // Update position
    ball.x += ball.vx;
    ball.y += ball.vy;
}

void handleBoundaryCollisions(BallState& ball) {
    // Left boundary
    if (ball.x < BALL_SIZE) {
        ball.x = BALL_SIZE;
        ball.vx = -ball.vx * BOUNCE_COEFFICIENT;
    }
    
    // Right boundary
    if (ball.x > screenWidth - BALL_SIZE) {
        ball.x = screenWidth - BALL_SIZE;
        ball.vx = -ball.vx * BOUNCE_COEFFICIENT;
    }
    
    // Top boundary
    if (ball.y < BALL_SIZE) {
        ball.y = BALL_SIZE;
        ball.vy = -ball.vy * BOUNCE_COEFFICIENT;
    }
    
    // Bottom boundary
    if (ball.y > screenHeight - BALL_SIZE) {
        ball.y = screenHeight - BALL_SIZE;
        ball.vy = -ball.vy * BOUNCE_COEFFICIENT;
    }
}

void renderBall(const BallState& ball) {
    // Erase previous position
    if (ball.lastX >= 0) {
        int eraseRadius = (int)BALL_SIZE + 2;
        M5.Display.fillCircle(ball.lastX, ball.lastY, eraseRadius, BACKGROUND_COLOR);
    }
    
    // Draw new position
    M5.Display.drawSpot((int)ball.x, (int)ball.y, BALL_SIZE, BALL_COLOR);
    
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

BallState initializeBall( BallState b ) {
  b = {0, 0, 0, 0, 0, -1, -1};
  b.x = (float)random(screenWidth);
  b.y = (float)random(screenHeight);

  return(b);
}
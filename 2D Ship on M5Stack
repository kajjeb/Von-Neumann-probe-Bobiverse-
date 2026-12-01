#include <M5Cardputer.h>
#include <math.h>

// Struct definition matching your physics engine structure
struct Ship {
    float x, y;
    float vx, vy;
    float angle;
    float fuel;
};

// Start the ship directly centered on the Cardputer screen boundary parameters
Ship playerShip = { 120.0f, 67.0f, 0.0f, 0.0f, 0.0f, 100.0f };

// Fixed step interval framework
const float dt = 0.033f; 

void stepShip(Ship& s, float thrust, float turnRate, float dt) {
    // 1. Pivot direction step
    s.angle += turnRate * dt;

    // Boundary wrapping for angles to manage floating stability
    if (s.angle > M_PI)  s.angle -= 2.0f * M_PI;
    if (s.angle < -M_PI) s.angle += 2.0f * M_PI;

    // 2. Thrust calculation with fuel level verification
    float actualThrust = 0.0f;
    if (s.fuel > 0.0f && thrust > 0.0f) {
        actualThrust = thrust;
        s.fuel -= thrust * dt * 2.5f; 
        if (s.fuel < 0.0f) s.fuel = 0.0f;
    }

    float ax = cosf(s.angle) * actualThrust;
    float ay = sinf(s.angle) * actualThrust;

    // 3. Inertia dampening factor (Simulated vacuum drag)
    float dragFactor = expf(-0.2f * dt); 
    s.vx = (s.vx + ax * dt) * dragFactor;
    s.vy = (s.vy + ay * dt) * dragFactor;

    // 4. Update vector map positioning coordinates
    s.x += s.vx * dt;
    s.y += s.vy * dt;

    // 5. Hard boundary wrapping for 240x135 viewport resolution limits
    if (s.x < 0)   s.x += 240.0f;
    if (s.x > 240) s.x -= 240.0f;
    if (s.y < 0)   s.y += 135.0f;
    if (s.y > 135) s.y -= 135.0f;
}

void setup() {
    // Initialize using the dedicated M5Cardputer core interface
    auto cfg = M5.config();
    M5Cardputer.begin(cfg, true);
    
    
    // Explicitly configure display parameters using M5Cardputer.Display
    M5Cardputer.Display.init();
    M5Cardputer.Display.setRotation(1); 
    M5Cardputer.Display.fillScreen(BLACK);
    M5Cardputer.Display.setTextSize(1);
}

void loop() {
    M5Cardputer.update(); // Poll keyboard states through the class handler

    float thrust = 0.0f;
    float turnRate = 0.0f;

    // Map control tracking onto the dedicated keyboard matrix class instance
    // Use Key_ constants instead of character literals
    if (M5Cardputer.Keyboard.isKeyPressed('w')) thrust = 45.0f;
    if (M5Cardputer.Keyboard.isKeyPressed('a')) turnRate = -4.5f;
    if (M5Cardputer.Keyboard.isKeyPressed('d')) turnRate = 4.5f;
    if (M5Cardputer.Keyboard.isKeyPressed('r')) playerShip.fuel = 100.0f;

  
    // Process step execution
    stepShip(playerShip, thrust, turnRate, dt);

    // Frame drawing routine targeting M5Cardputer display interface
    M5Cardputer.Display.fillScreen(BLACK);

    // Render orientation path guide vector lines
    int sX = (int)playerShip.x;
    int sY = (int)playerShip.y;
    int tX = sX + (int)(cosf(playerShip.angle) * 10.0f);
    int tY = sY + (int)(sinf(playerShip.angle) * 10.0f);

    M5Cardputer.Display.drawLine(sX, sY, tX, tY, GREEN);
    M5Cardputer.Display.fillCircle(tX, tY, 2, CYAN);

    // Dynamic HUD readout panels
    M5Cardputer.Display.setTextColor(WHITE);
    M5Cardputer.Display.setCursor(4, 4);
    M5Cardputer.Display.printf("X: %3.1f Y: %3.1f", playerShip.x, playerShip.y);
    M5Cardputer.Display.setCursor(4, 14);
    M5Cardputer.Display.printf("V: %2.1f", sqrtf(playerShip.vx*playerShip.vx + playerShip.vy*playerShip.vy));
    M5Cardputer.Display.setCursor(160, 4);
    M5Cardputer.Display.printf("FUEL: %3.0f%%", playerShip.fuel);

    delay((int)(dt * 1000.0f));
}

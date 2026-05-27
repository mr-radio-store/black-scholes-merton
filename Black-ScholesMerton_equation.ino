/*
Simulate time-serie financial data with Black-ScholesMerton equation

***
The Equation
The general form of the Black-Scholes PDE is:
∂V∂t+12σ2S2∂2V∂S2+rS∂V∂S−rV=0
∂t∂V​+21​σ2S2∂S2∂2V​+rS∂S∂V​−rV=0
🔍 Variables Explained:
    V(S,t)V(S,t): the price of the option as a function of stock price SS and time tt
    SS: the current price of the underlying stock
    tt: the current time
    σσ: the volatility of the stock (standard deviation of returns)
    rr: the risk-free interest rate
    ∂V∂t∂t∂V​: the time derivative of the option price
    ∂V∂S∂S∂V​: the first derivative of the option price with respect to stock price
    ∂2V∂S2∂S2∂2V​: the second derivative of the option price with respect to stock price
***

Hardware Requirement UNO, Analog Joystick and ST7735S

1. Wiring: ST7735S TFT + Arduino Uno
TFT Pin	Arduino Uno	Function
VCC	5V	Power
GND	GND	Ground
CS	D10	Chip Select
RESET	D8	Reset
DC or A0	D9	Data/Command select
SDA	D11	SPI Data (MOSI)
SCL	D13	SPI Clock (SCK)
LED or BLK	3.3V or 100Ω to 5V	Backlight
2. Analog Joystick to Arduino Uno (unchanged)
Joystick Pin	Arduino Uno
GND	GND
VCC	5V
VRx	A0
VRy	A1
SW	D2
*/

#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include <math.h>

// === TFT Pins and Setup ===
#define TFT_CS     10
#define TFT_RST    9
#define TFT_DC     8
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// === Math Constants ===
#define M_PI 3.14159265358979323846

// === Option Parameters ===
float S = 100.0;    // Initial stock price
float K = 100.0;    // Strike price
float r = 0.05;     // Risk-free rate
float sigma = 0.2;  // Volatility
float T = 1.0;      // Initial time to maturity
int steps = 100;    // Time steps in plot
float maxPrice = 25.0; // Max option value for display scaling

// === Normal CDF Approximation ===
float norm_cdf(float x) {
  float k = 1.0 / (1.0 + 0.2316419 * fabs(x));
  float k_sum = k * (0.319381530 + k * (-0.356563782 +
                  k * (1.781477937 + k * (-1.821255978 + k * 1.330274429))));
  float gauss = (1.0 / sqrt(2 * M_PI)) * exp(-0.5 * x * x);
  float cdf = 1.0 - gauss * k_sum;
  return (x >= 0.0) ? cdf : 1.0 - cdf;
}

// === Black-Scholes Call Option Price ===
float black_scholes_call(float S, float K, float T, float r, float sigma) {
  if (T <= 0.0) return max(0.0, S - K); // At maturity
  float d1 = (log(S / K) + (r + 0.5 * sigma * sigma) * T) / (sigma * sqrt(T));
  float d2 = d1 - sigma * sqrt(T);
  return S * norm_cdf(d1) - K * exp(-r * T) * norm_cdf(d2);
}

void draw_labels() {
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(0, 0);
  tft.println("Black-Scholes Call");

  tft.setCursor(0, 10);
  tft.println("C = S*N(d1) - K*e^-rT*N(d2)");

  tft.drawLine(20, 120, 150, 120, ST77XX_WHITE); // x-axis
  tft.drawLine(20, 40, 20, 120, ST77XX_WHITE);   // y-axis

  tft.setCursor(2, 40);
  tft.print(maxPrice, 1);
  tft.setCursor(2, 115);
  tft.print("0");
}

float random_walk(float price, float sigma) {
  float noise = (random(-100, 100) / 100.0);  // random float in [-1, 1]
  return price * exp(sigma * noise * 0.05);   // Geometric Brownian motion step
}

void setup() {
  randomSeed(analogRead(A0));  // Seed randomness
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  tft.fillScreen(ST77XX_BLACK);
}

void loop() {
  tft.fillScreen(ST77XX_BLACK);
  draw_labels();

  float currentS = S;
  float currentT = T;
  int lastX = 0, lastY = 120;

  for (int i = 0; i < steps; i++) {
    float t = (float)i / steps;
    currentT = T - t * T;
    currentS = random_walk(currentS, sigma);

    float callPrice = black_scholes_call(currentS, K, currentT, r, sigma);

    int x = map(i, 0, steps, 21, 149);
    int y = map(callPrice, 0, maxPrice, 120, 41);  // Flip Y

    if (i > 0) {
      tft.drawLine(lastX, lastY, x, y, ST77XX_GREEN);
    }

    lastX = x;
    lastY = y;

    delay(40);  // Animation speed
  }

  delay(3000);  // Pause before next run
}

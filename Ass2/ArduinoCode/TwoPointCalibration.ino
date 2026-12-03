#include <Arduino_GFX_Library.h>

// Two-point calibration values
const float referenceTemp1 = 25.0; // Actual cold temp
const uint16_t ADCReading1 = 2700; // Measurd adc from cold

const float referenceTemp2 = 50.0; // Actual hot temperature
const uint16_t ADCReading2 = 5400; // Measured ADC from hot

// Calculate slope
float adcDifference = ADCReading2 - ADCReading1;
float calibrationSlope = (referenceTemp2 - referenceTemp1) / adcDifference;

// Calculate offset
float calibrationOffset =referenceTemp1 - calibrationSlope * ADCReading1;

#define TFT_CS   10
#define TFT_DC   8
#define TFT_RST  7
#define TFT_PWR  A2

bool enableTFT = true;

#define BLACK   0x0000
#define WHITE   0xFFFF
#define YELLOW  0xFFE0
#define GREEN   0x07E0
#define CYAN    0x07FF
#define RED     0xF800
#define GRAY    0x4208

Arduino_DataBus *bus = new Arduino_HWSPI(TFT_DC, TFT_CS);
Arduino_GFX *tft = new Arduino_ILI9488_18bit(bus, TFT_RST, 3, false);

const int lm35czPin = A0;
const int sensorPowerPin = A7;
const int sensorPowerUpDelay = 200;

bool powerDownSensor = false;

const unsigned long UPDATE_PERIOD_MS = 1000;
unsigned long lastUpdateMillis = 0;

uint16_t ADCReading = 0;
float currentTemp = 0.0;


#define CHART_POINTS 300

float chartCurrentHistory[CHART_POINTS];
int chartHead = 0;

int chartX = 35;
int chartY = 90;
int chartWidth = 435;
int chartHeight = 205;

uint16_t screenWidth = 0;
uint16_t screenHeight = 0;

const float tempMin = 0.0;
const float tempMax = 60.0;
const int gridDivisions = 5;

// Function declarations
void printText(const String &text, int x, int y, uint16_t color,
               uint8_t size, bool centerText = false);

void readLM35CZ();
void calculateCalibration();
void drawChartFrame();
void updateSweepPlot();


void setup() {
  Serial.begin(921600);
  while (!Serial && millis() < 3000);

  // ADC configuration
  analogReadResolution(14);
  analogReference(AR_INTERNAL);

  // Initialize display
  pinMode(TFT_PWR, OUTPUT);
  digitalWrite(TFT_PWR, LOW);
  delay(500);

  if (!tft->begin(20000000)) {
    Serial.println("TFT Initialization failed!");
    while (1);
  }

  tft->fillScreen(BLACK);

  screenWidth = tft->width();
  screenHeight = tft->height();

  // Power on sensor
  pinMode(sensorPowerPin, OUTPUT);

  if (!powerDownSensor) {
    digitalWrite(sensorPowerPin, HIGH);
    delay(sensorPowerUpDelay);
  }

  // Configure display
  if (enableTFT) {
    chartWidth = screenWidth - chartX - 10;
    chartHeight = screenHeight - chartY - 25;

    for (int i = 0; i < CHART_POINTS; i++) {
      chartCurrentHistory[i] = 0.0;
    }

    printText("TEL260: LM35CZ", 0, 8, CYAN, 2, true);

    printText("Counts:", 10, 35, WHITE, 2, false);
    printText("Current:", 10, 60, WHITE, 2, false);

    printText("- Inst", 370, 60, YELLOW, 2, false);

    drawChartFrame();
  } else {
    printText("TFT disabled", 0, (screenHeight / 2) - 8,
              WHITE, 2, true);
  }

  // Initial sensor reading
  readLM35CZ();
  lastUpdateMillis = millis();

  // Print calibration coefficients
  Serial.print("Calibration slope: ");
  Serial.println(calibrationSlope, 6);

  Serial.print("Calibration offset: ");
  Serial.println(calibrationOffset, 6);
}


void loop() {
  unsigned long now = millis();

  // Update sensor and display once per second
  if (now - lastUpdateMillis >= UPDATE_PERIOD_MS) {
    lastUpdateMillis += UPDATE_PERIOD_MS;

    readLM35CZ();

    if (enableTFT) {
      chartCurrentHistory[chartHead] = currentTemp;

      printText(String(ADCReading) + "    ", 110, 35,
                CYAN, 2, false);

      printText(String(currentTemp, 2) + " C   ", 110, 60,
                YELLOW, 2, false);

      updateSweepPlot();

      chartHead = (chartHead + 1) % CHART_POINTS;
    }
  }
}

void readLM35CZ() {

  if (powerDownSensor) {
    digitalWrite(sensorPowerPin, HIGH);
    delay(sensorPowerUpDelay);
  }

  // Read ADC
  ADCReading = analogRead(lm35czPin);

  if (powerDownSensor) {
    digitalWrite(sensorPowerPin, LOW);
  }

  // Apply two point calibration to ADC 
  currentTemp = calibrationSlope * ADCReading + calibrationOffset;
}

void drawChartFrame() {
  tft->drawRect(chartX, chartY, chartWidth, chartHeight, WHITE);
  tft->setTextSize(1);
  tft->setTextColor(GRAY);

  for (int i = 0; i <= gridDivisions; i++) {
    int yVal = chartY + (chartHeight * i / gridDivisions);
    float tempVal = tempMax - (i * (tempMax - tempMin) / (float)gridDivisions);

    tft->drawFastHLine(chartX + 1, yVal, chartWidth - 2, GRAY);
    tft->setCursor(chartX - 28, yVal - 3);
    tft->print((int)tempVal);
    tft->print("C");
  }

  printText("5 Minutes Sweep", chartX + (chartWidth / 2) - 45, chartY + chartHeight + 8, WHITE, 1, false);
}

void updateSweepPlot() {
  int prevHead = (chartHead == 0) ? (CHART_POINTS - 1) : (chartHead - 1);

  // Map 300 data points across the chart width
  int x1 = chartX + 1 + map(prevHead, 0, CHART_POINTS - 1, 0, chartWidth - 3);
  int x2 = chartX + 1 + map(chartHead, 0, CHART_POINTS - 1, 0, chartWidth - 3);

  // 1. Erase thin 8-pixel slice starting right after x1 so the previous cursor is always cleared
  int eraseW = 8;
  int eraseX = (chartHead == 0) ? (chartX + 1) : (x1 + 1);
  if (eraseX + eraseW > chartX + chartWidth - 1) {
    eraseW = (chartX + chartWidth - 1) - eraseX;
  }
  if (eraseW > 0) {
    tft->fillRect(eraseX, chartY + 1, eraseW, chartHeight - 2, BLACK);

    // 2. Redraw grid lines in erased slice
    for (int i = 1; i < gridDivisions; i++) {
      int yVal = chartY + (chartHeight * i / gridDivisions);
      tft->drawFastHLine(eraseX, yVal, eraseW, GRAY);
    }
  }

  // Skip line drawing across wrap-around boundary (from right edge back to left)
  if (chartHead == 0) return;

  // 3. Map temperature values to Y coordinates
  int yCurr1 = chartY + chartHeight - map(constrain(chartCurrentHistory[prevHead], tempMin, tempMax) * 10, tempMin * 10, tempMax * 10, 2, chartHeight - 2);
  int yCurr2 = chartY + chartHeight - map(constrain(chartCurrentHistory[chartHead], tempMin, tempMax) * 10, tempMin * 10, tempMax * 10, 2, chartHeight - 2);

  // 4. Draw new single line segment
  tft->drawLine(x1, yCurr1, x2, yCurr2, YELLOW);

  // 5. Draw vertical cursor line showing active write position
  // (Comment out this block if you prefer no leading white cursor line at all)
  if (x2 + 1 < chartX + chartWidth - 1) {
    tft->drawFastVLine(x2 + 1, chartY + 1, chartHeight - 2, WHITE);
  }
}

void printText(const String &text, int x, int y, uint16_t color, uint8_t size, bool centerText) {
  tft->setTextSize(size);
  tft->setTextColor(color, BLACK); 

  int targetX = x;
  if (centerText) {
    int16_t x1, y1;
    uint16_t text_width, text_height;
    tft->getTextBounds(text, 0, y, &x1, &y1, &text_width, &text_height);

    targetX = (screenWidth - text_width) / 2;
    if (targetX < 0) targetX = 0; 
  }

  tft->setCursor(targetX, y);
  tft->print(text);
}
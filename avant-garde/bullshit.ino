#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define S_WIDTH 128
#define S_HEIGHT 64

// #define WHITE 1

#define OLED_RESET     -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SSD1306 display(S_WIDTH, S_HEIGHT, &Wire, OLED_RESET);

#define POT 35

int max(int a, int b) {
  return a > b? a : b;
}

int min(int a, int b) {
  return a < b? a : b;
}

void setup(void) {
  Wire.setClock(400000);
  setCpuFrequencyMhz(240);
  Serial.begin(9600);
  
  delay(500);

  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); // Don't proceed, loop forever
  }
  // display.fillRect(0, 0, 128, 64, WHITE);
  display.display();

  // delay(1000);

  display.clearDisplay();

}


int x = 0;

int yStart = 0;
int yEnd = S_HEIGHT;
int deelay = 0;

int last = 0;
int current = 0;

void loop(void) {
  int potVal = analogRead(POT);
  // // int newFreq = min(max(20, potVal), 240);

  deelay = (static_cast<double>(potVal)/4095) * 128;

  

  // // setCpuFrequencyMhz(newFreq);
  // // Serial.printf("pot: %d; x: %d\n", potVal, x);

  // for(; ++yStart <= S_HEIGHT;) {
  //   display.drawPixel(x, yStart, 1);
  // }
  // display.display();
  // yStart = 0;
  

  // if (x > S_WIDTH) { 
  //   x = 0; 
  //   display.clearDisplay();
  //   }

  // x+= 2 ;
  // delay(deelay);

  last = millis();
  for (int r = 0; r < 64; r++) {
    for (int w = 0; w < deelay; w++) {
      display.drawPixel(w, r, frame[r][w]);
    }
  }

  display.display();
  current = millis();
  Serial.println(current - last);
  display.clearDisplay();
  }



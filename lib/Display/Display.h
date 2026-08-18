#pragma once



#include <Arduino.h>

#include <Adafruit_GFX.h>

#include <Adafruit_ST7735.h>

#include <SPI.h>



class Display {

public:

  Display(uint8_t cs, uint8_t dc, uint8_t rst);



  void begin();



  void renderMainScreen(float weightKg, float tempC, float humidity, bool rain,

                        bool rackOutdoor, uint8_t fanSpeed,

                        bool bluetoothConnected, const char* state,

                        const char* warningMessage, float dryingProgress,
                        bool limitSwitchTriggered);



  void renderMenu(const char* title, const char* item1, const char* item2,

                  const char* item3, int selectedIndex);

  void clear();

  void resetInitialization();



private:

  Adafruit_ST7735 tft_;

}; 


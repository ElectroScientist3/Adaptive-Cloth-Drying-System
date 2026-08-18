#pragma once

#include <Arduino.h>

class Bluetooth {
 public:
  Bluetooth(HardwareSerial& serial, uint32_t baud);
  void begin();
  bool available() const;
  String readLine();
  void writeStatus(const char* message);
  void sendSensorData(float weight, float temperature, float humidity, 
                      uint8_t fanSpeed, bool rainDetected, bool isOutdoor, float dryingPercent);
  void sendRainNotification();
  void sendShadeErrorNotification();
  void sendDryingCompletedNotification();
  void sendCurtainPositionNotification(bool isOutdoor);
  void processIncomingMessages();
  bool connected() const;

 private:
  HardwareSerial& serial_;
  uint32_t baud_;
  bool connected_;
};

#include "Bluetooth.h"

Bluetooth::Bluetooth(HardwareSerial& serial, uint32_t baud)
    : serial_(serial), baud_(baud), connected_(false) {}

void Bluetooth::begin() {
  serial_.begin(baud_);
  connected_ = true;
}

bool Bluetooth::available() const {
  return serial_.available() > 0;
}

String Bluetooth::readLine() {
  String line = "";
  while (serial_.available() > 0) {
    const char ch = static_cast<char>(serial_.read());
    if (ch == '\r' || ch == '\n') {
      if (line.length() > 0) {
        break;
      }
      continue;
    }
    line += ch;
  }
  return line;
}

void Bluetooth::writeStatus(const char* message) {
  if (message == nullptr) {
    return;
  }
  serial_.println(message);
}

void Bluetooth::sendSensorData(float weight, float temperature, float humidity, 
                                uint8_t fanSpeed, bool rainDetected, bool isOutdoor, float dryingPercent) {
  if (!connected_) {
    return;
  }
  
  // Send data sequentially with clear structure
  serial_.println("=== SENSOR DATA ===");
  
  // Weight
  char weightBuf[40];
  snprintf(weightBuf, sizeof(weightBuf), "WEIGHT: %d.%02d kg",
           (int)weight, (int)((weight - (int)weight) * 100));
  serial_.println(weightBuf);
  
  // Temperature
  char tempBuf[40];
  snprintf(tempBuf, sizeof(tempBuf), "TEMP: %d.%d °C",
           (int)temperature, (int)((temperature - (int)temperature) * 10));
  serial_.println(tempBuf);
  
  // Humidity
  char humidityBuf[40];
  snprintf(humidityBuf, sizeof(humidityBuf), "HUMIDITY: %d.%d %%",
           (int)humidity, (int)((humidity - (int)humidity) * 10));
  serial_.println(humidityBuf);
  
  // Fan Speed
  char fanBuf[40];
  snprintf(fanBuf, sizeof(fanBuf), "FAN SPEED: %d/255",
           fanSpeed);
  serial_.println(fanBuf);
  
  // Rain Status
  char rainBuf[40];
  snprintf(rainBuf, sizeof(rainBuf), "RAIN: %s",
           rainDetected ? "DETECTED" : "NO");
  serial_.println(rainBuf);
  
  // Position
  char posBuf[40];
  snprintf(posBuf, sizeof(posBuf), "POSITION: %s",
           isOutdoor ? "OUTDOOR" : "PROTECTED");
  serial_.println(posBuf);
  
  // Drying Progress
  char dryingBuf[40];
  uint8_t dryingPercPercentage = (uint8_t)(dryingPercent * 100);
  snprintf(dryingBuf, sizeof(dryingBuf), "DRYING: %d%%",
           dryingPercPercentage);
  serial_.println(dryingBuf);
  if (dryingPercent >= 1.0f) {
    serial_.println("STATUS: Drying completed!");
  }
  
  serial_.println("=================");
  serial_.println();
}


void Bluetooth::sendRainNotification() {
  if (!connected_) {
    return;
  }
  serial_.println();
  serial_.println("╔════════════════════════════════════╗");
  serial_.println("║    ⚠️  RAIN DETECTED  ⚠️            ║");
  serial_.println("╚════════════════════════════════════╝");
  serial_.println("ACTION: Moving curtain to protected position");
  serial_.println("STATUS: System activated");
  serial_.println();
}

void Bluetooth::sendShadeErrorNotification() {
  if (!connected_) {
    return;
  }

  serial_.println();
  serial_.println("╔════════════════════════════════════╗");
  serial_.println("║    ⚠️ SHADE ERROR ⚠️             ║");
  serial_.println("╚════════════════════════════════════╝");
  serial_.println("ACTION: Restore the shade to normal position");
  serial_.println("STATUS: Limit switch not triggered within timeout");
  serial_.println();
}

void Bluetooth::sendDryingCompletedNotification() {
  if (!connected_) {
    return;
  }

  serial_.println();
  serial_.println("╔════════════════════════════════════╗");
  serial_.println("║    ⚠️ DRYING COMPLETED ⚠️        ║");
  serial_.println("╚════════════════════════════════════╝");
  serial_.println("STATUS: Laundry is dry and curtain is moving back inside");
  serial_.println();
}

void Bluetooth::sendCurtainPositionNotification(bool isOutdoor) {
  if (!connected_) {
    return;
  }

  serial_.println();
  serial_.println("╔════════════════════════════════════╗");
  serial_.println("║  ⚠️ CURTAIN POSITION CHANGED ⚠️  ║");
  serial_.println("╚════════════════════════════════════╝");
  serial_.println(isOutdoor ? "POSITION: OUTDOOR" : "POSITION: INDOOR");
  serial_.println(isOutdoor ? "STATUS: Curtain moved to outdoor position" : "STATUS: Curtain moved to indoor position");
  serial_.println();
}

void Bluetooth::processIncomingMessages() {
  if (!available()) {
    return;
  }
  
  String message = readLine();
  if (message.length() > 0) {
    // Print received message to serial terminal for debugging
    Serial.print("[BT RX] ");
    Serial.println(message);
  }
}

bool Bluetooth::connected() const {
  return connected_;
}

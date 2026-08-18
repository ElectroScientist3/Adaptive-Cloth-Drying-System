#include <Arduino.h>

#include <EEPROM.h>
#include <math.h>
#include <string.h>

#include "config.h"
#include "Display.h"
#include "WeightSensor.h"
#include "Environment.h"
#include "RainSensor.h"
#include "Rack.h"
#include "Safety.h"
#include "Buttons.h"
#include "Bluetooth.h"
#include "FanController.h"

namespace {
constexpr uint32_t kEnvironmentReadMs = 2000;
constexpr uint32_t kWeightReadMs = 250;
constexpr uint32_t kBluetoothReadMs = 200;
constexpr uint32_t kBluetoothSendDataMs = 5000;
constexpr uint32_t kStartGestureMs = 1000;
constexpr uint32_t kTemporaryMessageMs = 4000;
constexpr uint32_t kDryingFaultActionMs = 5000;
constexpr uint8_t kEnvironmentFailureLimit = 3;
constexpr float kMinimumDryingWeightKg = 0.3f;
constexpr float kDisplayDelta = 0.08f;
constexpr uint8_t kDefaultDryingPercent = 10;
constexpr uint8_t kMinDryingPercent = 10;
constexpr uint8_t kMaxDryingPercent = 60;
constexpr uint8_t kHistoryMaxEntries = 8;
constexpr uint16_t kPercentEepromAddress = 0;
constexpr uint16_t kHistoryEepromAddress = 16;

enum class UiMode {
  Main,
  SettingsMenu,
  PercentAdjust,
  History
};

struct DryingHistoryEntry {
  uint8_t percent = 0;
  float startWeightKg = 0.0f;
  float endWeightKg = 0.0f;
  uint32_t durationSeconds = 0;
  bool completed = false;
};

struct DryingHistoryStore {
  uint8_t count = 0;
  DryingHistoryEntry entries[kHistoryMaxEntries];
};

enum class SystemState {
  Initializing,
  Idle,
  Monitoring,
  Drying,
  MovingOutdoor,
  MovingProtected,
  Fault,
  Recovery
};

SystemState currentState = SystemState::Initializing;
float lastRenderedWeight = -999.0f;
float lastRenderedTemp = -999.0f;
float lastRenderedHumidity = -999.0f;
uint8_t lastRenderedFan = 255;
bool lastRenderedRain = false;
bool lastRenderedRackOutdoor = false;
bool lastRenderedBluetooth = false;
float lastRenderedProgress = -1.0f;
const char* lastRenderedState = "";
const char* lastRenderedWarning = "";
SystemState lastNonFaultState = SystemState::Idle;

Display display(config::kDisplayCsPin, config::kDisplayDcPin, config::kDisplayResetPin);
WeightSensor weightSensor;
Environment environment(config::kDhtPin);
RainSensor rainSensor(config::kRainSensorDigitalPin);
Rack rack(config::kServoPin, config::kLimitSwitchOutdoorPin);
Safety safety;
Buttons buttons(config::kButtonUpPin, config::kButtonDownPin, config::kButtonEnterPin);
Bluetooth bluetooth(Serial1, config::kBluetoothBaud);
FanController fanController;

uint8_t fanSpeed = 0;
bool rainDetected = false;
bool rainWasPreviouslyDetected = false;
bool shadeErrorNotified = false;
bool bluetoothConnected = false;
RackPosition lastReportedRackPosition = RackPosition::Protected;
float dryingProgress = 0.0f;
float tempC = 0.0f;
float humidity = 0.0f;
uint32_t lastEnvironmentSample = 0;
bool lastEnvironmentReadValid = false;
uint8_t environmentReadFailures = 0;
uint32_t lastWeightSample = 0;
uint32_t lastBluetoothPoll = 0;
uint32_t lastBluetoothDataSend = 0;
char stateText[20] = "Initializing";
char warningText[64] = "System OK";
UiMode currentUiMode = UiMode::Main;
uint8_t selectedDryPercent = kDefaultDryingPercent;
uint8_t settingsMenuIndex = 0;
uint8_t historyMenuIndex = 0;
float dryingStartWeightKg = 0.0f;
float dryingTargetWeightKg = 0.0f;
uint32_t dryingStartMs = 0;
bool dryingCycleActive = false;
uint32_t startGestureStartedMs = 0;
bool startGestureActive = false;
bool startGestureHandled = false;
uint32_t dryingFaultStartedMs = 0;
bool dryingFaultShouldInterrupt = false;
uint32_t warningExpiresAtMs = 0;
bool uiNeedsRedraw = true;
DryingHistoryStore dryingHistory;

void loadSelectedPercentFromEeprom() {
  const uint8_t storedPercent = EEPROM.read(kPercentEepromAddress);
  if (storedPercent >= kMinDryingPercent && storedPercent <= kMaxDryingPercent) {
    selectedDryPercent = storedPercent;
  } else {
    selectedDryPercent = kDefaultDryingPercent;
    EEPROM.update(kPercentEepromAddress, selectedDryPercent);
  }
}

void saveSelectedPercentToEeprom() {
  EEPROM.update(kPercentEepromAddress, selectedDryPercent);
}

void loadHistory() {
  DryingHistoryStore stored = {};
  EEPROM.get(kHistoryEepromAddress, stored);
  if (stored.count > kHistoryMaxEntries) {
    stored.count = 0;
    EEPROM.put(kHistoryEepromAddress, stored);
  }
  dryingHistory = stored;
}

void saveHistory() {
  EEPROM.put(kHistoryEepromAddress, dryingHistory);
}

void addHistoryEntry(bool completed, float startWeight, float endWeight,
                     uint32_t durationSeconds) {
  if (dryingHistory.count >= kHistoryMaxEntries) {
    for (uint8_t i = 1; i < kHistoryMaxEntries; ++i) {
      dryingHistory.entries[i - 1] = dryingHistory.entries[i];
    }
    dryingHistory.count = kHistoryMaxEntries - 1;
  }

  DryingHistoryEntry entry;
  entry.percent = selectedDryPercent;
  entry.startWeightKg = startWeight;
  entry.endWeightKg = endWeight;
  entry.durationSeconds = durationSeconds;
  entry.completed = completed;

  dryingHistory.entries[dryingHistory.count] = entry;
  dryingHistory.count += 1;
  saveHistory();
}

void setCurrentState(SystemState nextState);

void startDryingSession(float currentWeightKg) {
  dryingCycleActive = true;
  dryingStartWeightKg = currentWeightKg;
  dryingTargetWeightKg = dryingStartWeightKg * (1.0f - selectedDryPercent / 100.0f);
  dryingStartMs = millis();
  dryingProgress = 0.0f;
  warningExpiresAtMs = 0;
  strcpy(warningText, "Drying started");
  setCurrentState(SystemState::Drying);
  rack.moveTo(rainDetected ? RackPosition::Protected : RackPosition::Outdoor);
}

void showTemporaryWarning(const char* message, uint32_t now) {
  strcpy(warningText, message);
  warningExpiresAtMs = now + kTemporaryMessageMs;
}

void finishDryingCycle(bool completed, float finalWeightKg, uint32_t now) {
  if (!dryingCycleActive) {
    return;
  }

  addHistoryEntry(completed, dryingStartWeightKg, finalWeightKg,
                  (now - dryingStartMs) / 1000UL);
  dryingCycleActive = false;
  dryingProgress = completed ? 1.0f : dryingProgress;
  fanSpeed = 0;
  analogWrite(config::kFanPwmPin, 0);

  if (completed) {
    strcpy(warningText, "drying is completed");
    bluetooth.sendDryingCompletedNotification();
    rack.moveTo(RackPosition::Protected);
    setCurrentState(SystemState::Idle);
  } else {
    strcpy(warningText, "drying interrupted");
    setCurrentState(SystemState::Idle);
  }
}

void setCurrentState(SystemState nextState) {
  currentState = nextState;
  switch (currentState) {
    case SystemState::Initializing:
      strcpy(stateText, "Initializing");
      break;
    case SystemState::Idle:
      strcpy(stateText, "Idle");
      break;
    case SystemState::Monitoring:
      strcpy(stateText, "Monitoring");
      break;
    case SystemState::Drying:
      strcpy(stateText, "Drying");
      break;
    case SystemState::MovingOutdoor:
      strcpy(stateText, "MovingOut");
      break;
    case SystemState::MovingProtected:
      strcpy(stateText, "MovingSafe");
      break;
    case SystemState::Fault:
      strcpy(stateText, "Fault");
      break;
    case SystemState::Recovery:
      strcpy(stateText, "Recovery");
      break;
    default:
      strcpy(stateText, "Unknown");
      break;
  }
}

void requestDisplayRefresh() {
  lastRenderedWeight = -999.0f;
  lastRenderedTemp = -999.0f;
  lastRenderedHumidity = -999.0f;
  lastRenderedFan = 255;
  lastRenderedRain = !rainDetected;
  lastRenderedRackOutdoor = (rack.currentPosition() == RackPosition::Outdoor);
  lastRenderedBluetooth = !bluetoothConnected;
  lastRenderedProgress = -1.0f;
  lastRenderedState = "";
  lastRenderedWarning = "";
}

void updateFan() {
  const bool fanModeActive =
      dryingCycleActive && rack.currentPosition() == RackPosition::Protected;
  const EnvironmentSample sample = environment.read();
  fanController.update(sample.temperatureC, sample.humidity, fanModeActive,
                        lastEnvironmentReadValid);
  fanSpeed = fanController.getFanPercent();

  const uint8_t pwmValue = static_cast<uint8_t>(
      (static_cast<uint16_t>(fanSpeed) * config::kFanMaxPwm) /
      config::kFanMaxPercent);
  analogWrite(config::kFanPwmPin, pwmValue);
}

void updateDisplay() {
  const float weight = weightSensor.getWeightKg();
  const bool valueChanged = (fabs(weight - lastRenderedWeight) > kDisplayDelta) ||
                            (fabs(tempC - lastRenderedTemp) > 0.1f) ||
                            (fabs(humidity - lastRenderedHumidity) > 0.5f) ||
                            (fanSpeed != lastRenderedFan) ||
                            (rainDetected != lastRenderedRain) ||
                            (rack.currentPosition() == RackPosition::Outdoor) != lastRenderedRackOutdoor ||
                            (bluetoothConnected != lastRenderedBluetooth) ||
                            (fabs(dryingProgress - lastRenderedProgress) > 0.03f) ||
                            (strcmp(stateText, lastRenderedState) != 0) ||
                            (strcmp(warningText, lastRenderedWarning) != 0);

  if (!valueChanged) {
    return;
  }

  display.renderMainScreen(weight, tempC, humidity, rainDetected,
                          rack.currentPosition() == RackPosition::Outdoor, fanSpeed,
                          bluetoothConnected, stateText, warningText, dryingProgress,
                          !rack.isAtOutdoorLimit());

  lastRenderedWeight = weight;
  lastRenderedTemp = tempC;
  lastRenderedHumidity = humidity;
  lastRenderedFan = fanSpeed;
  lastRenderedRain = rainDetected;
  lastRenderedRackOutdoor = rack.currentPosition() == RackPosition::Outdoor;
  lastRenderedBluetooth = bluetoothConnected;
  lastRenderedProgress = dryingProgress;
  lastRenderedState = stateText;
  lastRenderedWarning = warningText;
}

void handleBluetooth() {
  if (!bluetooth.available()) {
    return;
  }

  const String message = bluetooth.readLine();
  if (message.length() == 0) {
    return;
  }

  const String cmd = message;
  if (cmd.indexOf("OUT") >= 0) {
    rack.moveTo(RackPosition::Outdoor);
    bluetooth.writeStatus("MOVE OUT");
  } else if (cmd.indexOf("SAFE") >= 0 || cmd.indexOf("PROTECTED") >= 0) {
    rack.moveTo(RackPosition::Protected);
    bluetooth.writeStatus("MOVE SAFE");
  } else {
    bluetooth.writeStatus("CMD? OUT/SAFE");
  }
}

void renderSettingsMenu() {
  const char* items[3] = {"Target %", "History", nullptr};
  display.renderMenu("SETTINGS", items[0], items[1], items[2], min(settingsMenuIndex, 1u));
}

void renderPercentMenu() {
  char percentLabel[16];
  snprintf(percentLabel, sizeof(percentLabel), "%d%%", selectedDryPercent);
  const char* items[3] = {"-", percentLabel, "+"};
  display.renderMenu("TARGET %", items[0], items[1], items[2], 1);
}

void renderHistoryMenu() {
  if (dryingHistory.count == 0) {
    display.renderMenu("HISTORY", "No history", nullptr, nullptr, 0);
    return;
  }

  char historyLine1[24] = "";
  char historyLine2[24] = "";
  char historyLine3[24] = "";

  for (uint8_t i = 0; i < min(static_cast<uint8_t>(3), dryingHistory.count); ++i) {
    const DryingHistoryEntry& entry = dryingHistory.entries[dryingHistory.count - 1 - i];
    const char* status = entry.completed ? "DONE" : "MISS";
    snprintf(i == 0 ? historyLine1 : (i == 1 ? historyLine2 : historyLine3),
         sizeof(historyLine1), "%s %d.%d/%d.%d %lus", status,
         static_cast<int>(entry.startWeightKg),
         static_cast<int>(entry.startWeightKg * 10) % 10,
         static_cast<int>(entry.endWeightKg),
         static_cast<int>(entry.endWeightKg * 10) % 10,
         static_cast<unsigned long>(entry.durationSeconds));
  }

  const char* items[3] = {historyLine1[0] ? historyLine1 : nullptr,
                          historyLine2[0] ? historyLine2 : nullptr,
                          historyLine3[0] ? historyLine3 : nullptr};
  display.renderMenu("HISTORY", items[0], items[1], items[2], historyMenuIndex % 3);
}

void initializeHardware() {
  pinMode(config::kFanPwmPin, OUTPUT);
  pinMode(config::kRainSensorDigitalPin, INPUT);
  pinMode(config::kLimitSwitchOutdoorPin, INPUT_PULLUP);

  analogWrite(config::kFanPwmPin, 0);

  loadSelectedPercentFromEeprom();
  loadHistory();

  display.begin();
  display.clear();
  buttons.begin();
  rainSensor.begin();
  rack.begin();
  safety.begin();
  bluetooth.begin();
  fanController.begin();

  if (!weightSensor.begin()) {
    strcpy(warningText, "ADC init fail");
  }
  if (!environment.begin()) {
    strcpy(warningText, "DHT init fail");
  }
  lastEnvironmentReadValid = environment.lastReadWasValid();

  setCurrentState(SystemState::Idle);
  lastRenderedState = stateText;
  lastRenderedWarning = warningText;
}
}  // namespace

void setup() {
  Serial.begin(config::kSerialBaud);
  initializeHardware();
  requestDisplayRefresh();
  updateDisplay();
}

void loop() {
  const uint32_t now = millis();
  buttons.update();

  const float currentWeightKg = weightSensor.getWeightKg();

  if (currentUiMode == UiMode::SettingsMenu) {
    if (buttons.longPressEnter()) {
      currentUiMode = UiMode::Main;
      display.resetInitialization();
      display.clear();
      requestDisplayRefresh();
      updateDisplay();
      uiNeedsRedraw = true;
      return;
    }

    if (buttons.up().risingEdge) {
      settingsMenuIndex = (settingsMenuIndex + 1) % 2;
      uiNeedsRedraw = true;
    }
    if (buttons.down().risingEdge) {
      settingsMenuIndex = (settingsMenuIndex + 1) % 2;
      uiNeedsRedraw = true;
    }
    if (buttons.enter().risingEdge) {
      display.resetInitialization();
      if (settingsMenuIndex == 0) {
        currentUiMode = UiMode::PercentAdjust;
      } else {
        currentUiMode = UiMode::History;
      }
      uiNeedsRedraw = true;
    }
    if (uiNeedsRedraw) {
      renderSettingsMenu();
      uiNeedsRedraw = false;
    }
    return;
  }

  if (currentUiMode == UiMode::PercentAdjust) {
    if (buttons.longPressEnter()) {
      saveSelectedPercentToEeprom();
      currentUiMode = UiMode::SettingsMenu;
      settingsMenuIndex = 0;
      display.resetInitialization();
      uiNeedsRedraw = true;
      return;
    }

    if (buttons.up().risingEdge || buttons.longPressUp()) {
      selectedDryPercent = min(static_cast<uint8_t>(selectedDryPercent + 1), static_cast<uint8_t>(kMaxDryingPercent));
      uiNeedsRedraw = true;
    }
    if (buttons.down().risingEdge || buttons.longPressDown()) {
      selectedDryPercent = max(static_cast<uint8_t>(kMinDryingPercent), static_cast<uint8_t>(selectedDryPercent - 1));
      uiNeedsRedraw = true;
    }
    if (uiNeedsRedraw) {
      renderPercentMenu();
      uiNeedsRedraw = false;
    }
    return;
  }

  if (currentUiMode == UiMode::History) {
    if (buttons.longPressEnter()) {
      currentUiMode = UiMode::SettingsMenu;
      settingsMenuIndex = 0;
      display.resetInitialization();
      uiNeedsRedraw = true;
      return;
    }
    if (buttons.up().risingEdge) {
      historyMenuIndex = (historyMenuIndex + 1) % 3;
      uiNeedsRedraw = true;
    }
    if (buttons.down().risingEdge) {
      historyMenuIndex = (historyMenuIndex + 2) % 3;
      uiNeedsRedraw = true;
    }
    if (uiNeedsRedraw) {
      renderHistoryMenu();
      uiNeedsRedraw = false;
    }
    return;
  }

  // Process Bluetooth early to prevent connection drops
  if (now - lastBluetoothPoll >= kBluetoothReadMs) {
    lastBluetoothPoll = now;
    bluetoothConnected = bluetooth.available();
    handleBluetooth();
  }
  
  // Process any incoming Bluetooth messages (for debugging)
  bluetooth.processIncomingMessages();

  rainDetected = rainSensor.isRaining();
  if (now - lastEnvironmentSample >= kEnvironmentReadMs) {
    lastEnvironmentSample = now;
    environment.update();
    lastEnvironmentReadValid = environment.lastReadWasValid();
    if (lastEnvironmentReadValid) {
      const EnvironmentSample sample = environment.read();
      tempC = sample.temperatureC;
      humidity = sample.humidity;
      environmentReadFailures = 0;
      if (warningExpiresAtMs == 0 && !dryingCycleActive) {
        strcpy(warningText, "System OK");
      }
    } else {
      if (environmentReadFailures < kEnvironmentFailureLimit) {
        ++environmentReadFailures;
      }
      if (warningExpiresAtMs == 0 &&
          environmentReadFailures >= kEnvironmentFailureLimit) {
        strcpy(warningText, "DHT read error");
      }
    }
  }

  if (now - lastWeightSample >= kWeightReadMs) {
    lastWeightSample = now;
    weightSensor.update();
    if (weightSensor.isValid() && dryingCycleActive) {
      const float weight = weightSensor.getWeightKg();
      const float weightLossTarget = dryingStartWeightKg - dryingTargetWeightKg;
      dryingProgress = weightLossTarget > 0.0f
                           ? constrain((dryingStartWeightKg - weight) /
                                           weightLossTarget,
                                       0.0f, 1.0f)
                           : 0.0f;
    } else if (!dryingCycleActive) {
      dryingProgress = 0.0f;
    }
  }

  const bool startGesturePressed = buttons.up().pressed && buttons.down().pressed;
  if (startGesturePressed) {
    if (!startGestureActive) {
      startGestureActive = true;
      startGestureStartedMs = now;
      startGestureHandled = false;
    }
    if (!startGestureHandled && now - startGestureStartedMs >= kStartGestureMs) {
      startGestureHandled = true;
      const float startWeightKg = weightSensor.getWeightKg();
      if (!dryingCycleActive && !rack.hasFault() && weightSensor.isValid() &&
          startWeightKg >= kMinimumDryingWeightKg) {
        startDryingSession(startWeightKg);
      } else if (!dryingCycleActive && !rack.hasFault()) {
        showTemporaryWarning("cloth is less then 300 g please put more clothe", now);
      }
    }
  } else {
    startGestureActive = false;
    startGestureStartedMs = 0;
    startGestureHandled = false;
  }

  if (dryingCycleActive && currentWeightKg <= dryingTargetWeightKg) {
    finishDryingCycle(true, currentWeightKg, now);
  }

  if (warningExpiresAtMs != 0 && now >= warningExpiresAtMs) {
    warningExpiresAtMs = 0;
    strcpy(warningText, "System OK");
  }

  // Send sensor data via Bluetooth every 5 seconds
  if (now - lastBluetoothDataSend >= kBluetoothSendDataMs) {
    lastBluetoothDataSend = now;
    const bool isOutdoor = rack.currentPosition() == RackPosition::Outdoor;
    bluetooth.sendSensorData(weightSensor.getWeightKg(), tempC, humidity, 
                             fanSpeed, rainDetected, isOutdoor, dryingProgress);
  }

  // Send rain notification when rain is first detected
  if (dryingCycleActive && rainDetected && !rainWasPreviouslyDetected) {
    rainWasPreviouslyDetected = true;
    bluetooth.sendRainNotification();
  } else if (!rainDetected && rainWasPreviouslyDetected) {
    rainWasPreviouslyDetected = false;
  }

  const RackPosition currentRackPosition = rack.currentPosition();
  if (currentRackPosition != lastReportedRackPosition) {
    lastReportedRackPosition = currentRackPosition;
    bluetooth.sendCurtainPositionNotification(currentRackPosition == RackPosition::Outdoor);
  }

  rack.update();

  if (rack.hasFault()) {
    lastNonFaultState = (currentState == SystemState::Fault) ? lastNonFaultState : currentState;
    setCurrentState(SystemState::Fault);
    strcpy(warningText, "shade error please restore the shade");
    if (dryingCycleActive && dryingFaultStartedMs == 0) {
      dryingFaultStartedMs = now;
      dryingFaultShouldInterrupt = true;
    }
    if (!shadeErrorNotified) {
      shadeErrorNotified = true;
      bluetooth.sendShadeErrorNotification();
    }
  } else {
    shadeErrorNotified = false;
    dryingFaultStartedMs = 0;
    dryingFaultShouldInterrupt = false;
    if (!dryingCycleActive) {
      setCurrentState(SystemState::Idle);
      fanSpeed = 0;
    } else {
      const bool sensorFault = !weightSensor.isValid() ||
               environmentReadFailures >= kEnvironmentFailureLimit;
      safety.update(rainDetected, false, sensorFault, false);
      if (safety.isFaultActive()) {
        setCurrentState(SystemState::Fault);
        strcpy(warningText, safety.message());
      } else if (rainDetected) {
        setCurrentState(SystemState::Monitoring);
        strcpy(warningText, safety.message());
        rack.moveTo(RackPosition::Protected);
      } else {
        setCurrentState(SystemState::Drying);
        strcpy(warningText, "System OK");
        rack.moveTo(RackPosition::Outdoor);
      }
    }
  }

  updateFan();

  if (buttons.enter().risingEdge) {
    if (currentState == SystemState::Fault) {
      rack.clearFault();
      dryingFaultStartedMs = 0;
      shadeErrorNotified = false;
      setCurrentState(dryingCycleActive ? lastNonFaultState : SystemState::Recovery);
      strcpy(warningText, dryingCycleActive ? "System OK" : "Recovery mode");
      return;
    }

    display.resetInitialization();
    currentUiMode = UiMode::SettingsMenu;
    settingsMenuIndex = 0;
    uiNeedsRedraw = true;
    return;
  }

  if (dryingCycleActive && dryingFaultShouldInterrupt &&
      dryingFaultStartedMs != 0 &&
      now - dryingFaultStartedMs >= kDryingFaultActionMs) {
    finishDryingCycle(false, weightSensor.getWeightKg(), now);
    rack.clearFault();
    dryingFaultStartedMs = 0;
    dryingFaultShouldInterrupt = false;
  }

  updateDisplay();
}
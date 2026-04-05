#include <ArduinoJson.h>
#include <HardwareSerial.h>
#include <ModbusMaster.h>
#include "config.h"

#define TINY_GSM_MODEM_SIM800
#define SerialAT Serial1
#define TINY_GSM_RX_BUFFER 1024

#include <TinyGsmClient.h>

#define MODEM_RST 5
#define MODEM_PWKEY 4
#define MODEM_POWER_ON 23
#define MODEM_TX 27
#define MODEM_RX 26

// RS485 connection for Device
#define MAX485_DE 33
#define MAX485_RE 33
#define MODBUS_RX_PIN 0
#define MODBUS_TX_PIN 15

// Data Variables
float voltage_1, current_1, power_1, energy_1;
float voltage_2, current_2, power_2, energy_2;
String statusMessage_1 = "No Error";
String statusMessage_2 = "No Error";

// Create UART
HardwareSerial modbusSerial_2(2);  // UART2 for device
ModbusMaster node1;
ModbusMaster node2;

TinyGsm modem(SerialAT);
TinyGsmClient client(modem);

unsigned long lastUpdateTime = 0;
const unsigned long updateInterval = 20000L;

// RS485 control for Device
void preTransmission() {
  digitalWrite(MAX485_DE, HIGH);
  digitalWrite(MAX485_RE, HIGH);
}

void postTransmission() {
  digitalWrite(MAX485_DE, LOW);
  digitalWrite(MAX485_RE, LOW);
}

// Generic Modbus Reader
int32_t readModbusRegister(ModbusMaster& node, uint16_t regAddress, uint16_t numRegs,
                           String& errorMsg, uint8_t slaveAddress) {
  node.begin(slaveAddress, modbusSerial_2);
  node.clearResponseBuffer();
  uint8_t result = node.readInputRegisters(regAddress, numRegs);
  if (result == node.ku8MBSuccess) {
    uint16_t lowWord = node.getResponseBuffer(0);
    uint16_t highWord = (numRegs == 2) ? node.getResponseBuffer(1) : 0;
    return ((uint32_t)highWord << 16) | lowWord;
  } else {
    switch (result) {
      case node.ku8MBResponseTimedOut:
        errorMsg = "Response Timeout";
        break;
      case node.ku8MBIllegalDataAddress:
        errorMsg = "Illegal Data Address";
        break;
      case node.ku8MBIllegalDataValue:
        errorMsg = "Illegal Data Value";
        break;
      case node.ku8MBIllegalFunction:
        errorMsg = "Illegal Function";
        break;
      case node.ku8MBInvalidCRC:
        errorMsg = "Invalid CRC";
        break;
      case node.ku8MBInvalidFunction:
        errorMsg = "Invalid Function";
        break;
      case node.ku8MBInvalidSlaveID:
        errorMsg = "Invalid Slave ID";
        break;
      case node.ku8MBSlaveDeviceFailure:
        errorMsg = "Slave Device Failure";
        break;
      default:
        errorMsg = "Unknown Error (E" + String(result, HEX) + ")";
        break;
    }
    return -1;
  }
}

// Read from Device 1
bool readPZEM017Data_1() {
  String err;
  int32_t v = readModbusRegister(node1, 0x0000, 1, err, 1);
  int32_t c = readModbusRegister(node1, 0x0001, 1, err, 1);
  int32_t p = readModbusRegister(node1, 0x0002, 2, err, 1);
  int32_t e = readModbusRegister(node1, 0x0004, 2, err, 1);

  voltage_1 = (v == -1) ? -1.0 : v * 0.01;
  current_1 = (c == -1) ? -1.0 : c * 0.01;
  power_1 = (p == -1) ? -1.0 : p * 0.1;
  energy_1 = (e == -1) ? -1.0 : e;
  statusMessage_1 =
      (v == -1 || c == -1 || p == -1 || e == -1) ? "Modbus_1 Error: " + err : "No Error";

  return (v != -1 && c != -1 && p != -1 && e != -1);
}

// Read from Device 2
bool readPZEM017Data_2() {
  String err;
  int32_t v = readModbusRegister(node2, 0x0000, 1, err, 2);
  int32_t c = readModbusRegister(node2, 0x0001, 1, err, 2);
  int32_t p = readModbusRegister(node2, 0x0002, 2, err, 2);
  int32_t e = readModbusRegister(node2, 0x0004, 2, err, 2);

  voltage_2 = (v == -1) ? -1.0 : v * 0.01;
  current_2 = (c == -1) ? -1.0 : c * 0.01;
  power_2 = (p == -1) ? -1.0 : p * 0.1;
  energy_2 = (e == -1) ? -1.0 : e;
  statusMessage_2 =
      (v == -1 || c == -1 || p == -1 || e == -1) ? "Modbus_2 Error: " + err : "No Error";

  return (v != -1 && c != -1 && p != -1 && e != -1);
}

// Connect to GPRS
bool connectGPRS() {
  DBG("Initializing modem...");
  if (!modem.init()) {
    DBG("Failed to restart modem, delaying 10s and retrying");
    return false;
  }

  String name = modem.getModemName();
  DBG("Modem Name:", name);

  String modemInfo = modem.getModemInfo();
  DBG("Modem Info:", modemInfo);

  if (modem.gprsConnect(apn, gprsUser, gprsPass)) {
    return true;
  }

  return false;
}

// Connect to desired Network Provider
bool connectToNetwork() {
  DBG("Checking network status...");
  if (!modem.isNetworkConnected()) {
    DBG("Network not connected. Attempting to reconnect...");
    modem.restart();
    if (!modem.waitForNetwork()) {
      DBG("Network connection failed");
      return false;
    }
  }

  if (!modem.isGprsConnected()) {
    DBG("GPRS not connected. Connecting to GPRS...");
    if (!modem.gprsConnect(apn, gprsUser, gprsPass)) {
      DBG("GPRS connection failed");
      return false;
    }
  }

  DBG("Network and GPRS connected");
  return true;
}

// Setup
void setup() {
  delay(10);

  // Device UART 2 Setup
  pinMode(MAX485_DE, OUTPUT);
  pinMode(MAX485_RE, OUTPUT);
  digitalWrite(MAX485_DE, LOW);
  digitalWrite(MAX485_RE, LOW);
  modbusSerial_2.begin(9600, SERIAL_8N1, MODBUS_RX_PIN, MODBUS_TX_PIN);

  node1.begin(1, modbusSerial_2);
  node1.preTransmission(preTransmission);
  node1.postTransmission(postTransmission);

  node2.begin(2, modbusSerial_2);
  node2.preTransmission(preTransmission);
  node2.postTransmission(postTransmission);

  delay(10);

  pinMode(MODEM_PWKEY, OUTPUT);
  pinMode(MODEM_RST, OUTPUT);
  pinMode(MODEM_POWER_ON, OUTPUT);
  digitalWrite(MODEM_PWKEY, LOW);
  digitalWrite(MODEM_RST, HIGH);
  digitalWrite(MODEM_POWER_ON, HIGH);

  SerialAT.begin(115200, SERIAL_8N1, MODEM_RX, MODEM_TX);

  // Connect GPRS first, then sync time
  connectGPRS();
}

// Loop Function
void loop() {
  // Check and reconnect if necessary
  if (!connectToNetwork()) {
    delay(10000);  // Wait before retrying
    return;
  }

  unsigned long currentMillis = millis();
  if (currentMillis - lastUpdateTime >= updateInterval) {
    lastUpdateTime = currentMillis;

    readPZEM017Data_1();
    delay(500);
    readPZEM017Data_2();

    if (client.connect(server, port)) {
      JsonDocument doc;
      doc["meter1"]["data"]["voltage"] = voltage_1;
      doc["meter1"]["data"]["current"] = current_1;
      doc["meter1"]["data"]["power"] = power_1;
      doc["meter1"]["data"]["energy"] = energy_1;
      doc["meter1"]["status"]["status"] = statusMessage_1;

      doc["meter2"]["data"]["voltage"] = voltage_2;
      doc["meter2"]["data"]["current"] = current_2;
      doc["meter2"]["data"]["power"] = power_2;
      doc["meter2"]["data"]["energy"] = energy_2;
      doc["meter2"]["status"]["status"] = statusMessage_2;

      String requestBody;
      serializeJson(doc, requestBody);

      client.println("POST " + String(resource) + " HTTP/1.1");
      client.println("Host: " + String(server));
      client.println("Content-Type: application/json");
      client.print("Content-Length: ");
      client.println(requestBody.length());
      client.println();
      client.println(requestBody);

      delay(100);  // Give time for response
      client.stop();
    }
  }
}

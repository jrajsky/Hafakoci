#include "core/accel.h"
#include <Wire.h>

namespace {

constexpr uint8_t REG_CHIP_ID = 0x00, REG_GYR_DATA = 0x0C, REG_ACC_DATA = 0x12, REG_CMD = 0x7E;
constexpr uint8_t REG_STEP_CNT = 0x78, REG_STEP_CONF0 = 0x7A, REG_STEP_CONF1 = 0x7B;   // hardware step counter
constexpr uint8_t CHIP_ID = 0xD1;
constexpr float ACC_LSB_PER_G = 16384.0f;     // default range +-2 g
constexpr float GYR_LSB_PER_DPS = 16.4f;      // default range +-2000 dps
uint8_t addr = 0;

bool readRegs(uint8_t reg, uint8_t* buf, uint8_t n) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(addr, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

void writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

}  // namespace

bool accelInit() {
  for (uint8_t a : {0x68, 0x69}) {            // the address is selected by the SAO pin
    addr = a;
    uint8_t id;
    if (readRegs(REG_CHIP_ID, &id, 1) && id == CHIP_ID) {
      writeReg(REG_CMD, 0x11);                // accelerometer: normal mode
      delay(5);                               // the gyroscope stays suspended (not used anywhere, in normal mode it draws ~0.9 mA)
      writeReg(REG_STEP_CONF0, 0x15);         // step counting, normal sensitivity (values from the Bosch driver)
      writeReg(REG_STEP_CONF1, 0x0B);         // bit 3 = step_cnt_en
      Serial.printf("BMI160: found at 0x%02X\n", addr);
      return true;
    }
  }
  addr = 0;
  Serial.println("BMI160: not found at 0x68 or 0x69 (check SDA/SCL/power, SAO)");
  return false;
}

void accelLog() {
  uint8_t b[12];
  if (!addr || !readRegs(REG_GYR_DATA, b, 12)) { Serial.println("BMI160: read error"); return; }
  auto v = [&](int i) { return (int16_t)(b[i] | b[i + 1] << 8); };
  Serial.printf("BMI160: acc %.2f %.2f %.2f g | gyr %.0f %.0f %.0f dps\n",
                v(6) / ACC_LSB_PER_G, v(8) / ACC_LSB_PER_G, v(10) / ACC_LSB_PER_G,
                v(0) / GYR_LSB_PER_DPS, v(2) / GYR_LSB_PER_DPS, v(4) / GYR_LSB_PER_DPS);
}

int32_t accelStepCount() {
  uint8_t b[2];
  if (!addr || !readRegs(REG_STEP_CNT, b, 2)) return -1;
  return (uint16_t)(b[0] | b[1] << 8);
}

bool accelOk() { return addr != 0; }

bool accelReadG(float& x, float& y) {
  uint8_t b[4];
  if (!addr || !readRegs(REG_ACC_DATA, b, 4)) return false;
  x = (int16_t)(b[0] | b[1] << 8) / ACC_LSB_PER_G;
  y = (int16_t)(b[2] | b[3] << 8) / ACC_LSB_PER_G;
  return true;
}

bool accelReadRaw(int16_t a[3]) {
  uint8_t b[6];
  if (!addr || !readRegs(REG_ACC_DATA, b, 6)) return false;
  for (int i = 0; i < 3; i++) a[i] = (int16_t)(b[2 * i] | b[2 * i + 1] << 8);
  return true;
}

// --- FIFO (scrubbing) ---
namespace {
constexpr uint8_t REG_FIFO_LEN = 0x22, REG_FIFO_DATA = 0x24, REG_ACC_RANGE = 0x41, REG_FIFO_CONF1 = 0x47;
}

bool accelFifoStart() {
  if (!addr) return false;
  writeReg(REG_ACC_RANGE, 0x08);            // +-8 g (4096 LSB/g)
  writeReg(REG_FIFO_CONF1, 0x40);           // FIFO: accelerometer only, no headers (frame = 6 B)
  writeReg(REG_CMD, 0xB0);                  // empty the FIFO
  return true;
}

void accelFifoStop() {
  if (!addr) return;
  writeReg(REG_FIFO_CONF1, 0x10);           // default state (nothing is stored)
  writeReg(REG_CMD, 0xB0);
  writeReg(REG_ACC_RANGE, 0x03);            // back to +-2 g
}

int accelFifoRead(int16_t out[][3], int max) {
  uint8_t b[240];
  if (!addr || !readRegs(REG_FIFO_LEN, b, 2)) return -1;
  int len = (b[0] | b[1] << 8) & 0x7FF;
  if (len > 600) { writeReg(REG_CMD, 0xB0); return 0; }   // long delay (the game stalled): discard old data
  int n = min(min(len / 6, max), 40);
  if (n <= 0) return 0;
  if (!readRegs(REG_FIFO_DATA, b, n * 6)) return -1;
  for (int i = 0; i < n; i++)
    for (int k = 0; k < 3; k++) out[i][k] = (int16_t)(b[i * 6 + 2 * k] | b[i * 6 + 2 * k + 1] << 8);
  return n;
}

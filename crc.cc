#include <bitset>
#include <cstdint>
#include <iostream>
#include <span>
#include <vector>

inline uint32_t rbit32(uint32_t value) {
  uint32_t result = 0;
  for (int i = 0; i < 32; ++i) {
    result <<= 1;
    result |= (value & 1);
    value >>= 1;
  }
  return result;
}

inline uint16_t rbit16(uint16_t value) {
  return rbit32(static_cast<uint32_t>(value)) >> 16;
}

inline uint32_t rbit8(uint8_t value) {
  return rbit32(static_cast<uint32_t>(value)) >> 24;
}

uint8_t crc8(std::span<const uint8_t> data, std::bitset<8> polynomial,
             bool refin = false, bool refout = false) {
  uint8_t crc = 0x00;
  const uint8_t poly = static_cast<uint8_t>(polynomial.to_ulong());
  for (uint8_t byte : data) {
    if (refin) {
      byte = __builtin_bitreverse8(byte);
    }
    crc ^= byte;
    for (int i = 0; i < 8; ++i) {
      if ((crc & 0x80u) != 0u) {
        crc = static_cast<uint8_t>((crc << 1) ^ poly);
      } else {
        crc = static_cast<uint8_t>(crc << 1);
      }
    }
  }
  if (refout) {
    crc = __builtin_arm_rbit(crc) >> 24;
  }
  return static_cast<uint8_t>(crc ^ 0x00);
}

uint16_t crc16(std::span<const uint8_t> data, std::bitset<16> polynomial,
               bool refin = false, bool refout = false) {
  uint16_t crc = 0x0000;
  const uint16_t poly = static_cast<uint16_t>(polynomial.to_ulong());
  for (uint8_t byte : data) {
    if (refin) {
      byte = rbit8(byte);
    }
    crc ^= static_cast<uint16_t>(byte) << 8;
    for (int i = 0; i < 8; ++i) {
      if ((crc & 0x8000u) != 0u) {
        crc = static_cast<uint16_t>((crc << 1) ^ poly);
      } else {
        crc = static_cast<uint16_t>(crc << 1);
      }
    }
  }
  if (refout) {
    crc = rbit16(crc);
  }
  return static_cast<uint16_t>(crc);
}

uint32_t crc32(std::span<const uint8_t> data, std::bitset<32> polynomial,
               bool refin = false, bool refout = false) {
  uint32_t crc = 0x00000000;
  const uint32_t poly = static_cast<uint32_t>(polynomial.to_ulong());
  for (uint8_t byte : data) {
    if (refin) {
      byte = rbit8(byte);
    }
    crc ^= static_cast<uint32_t>(byte) << 24;
    for (int i = 0; i < 8; ++i) {
      if ((crc & 0x80000000u) != 0u) {
        crc = static_cast<uint32_t>((crc << 1) ^ poly);
      } else {
        crc = static_cast<uint32_t>(crc << 1);
      }
    }
  }
  if (refout) {
    crc = rbit32(crc);
  }
  return static_cast<uint32_t>(crc);
}

constexpr std::array<uint8_t, 256> crc8_table(std::bitset<8> polynomial) {
  std::array<uint8_t, 256> table{};
  for (int i = 0; i < 256; ++i) {
    uint8_t crc = static_cast<uint8_t>(i);
    for (int j = 0; j < 8; ++j) {
      crc = (crc & 0x80u) != 0u ? (crc << 1) ^ (polynomial.to_ulong())
                                : (crc << 1);
    }
    table[i] = crc;
  }
  return table;
}

constexpr uint8_t crc8(std::span<const uint8_t> data,
                       const std::array<uint8_t, 256>& table,
                       bool refin = false, bool refout = false) {
  uint8_t crc = 0x00;
  for (uint8_t byte : data) {
    if (refin) {
      byte = __builtin_bitreverse8(byte);
    }
    crc = table[crc ^ byte];
  }
  if (refout) {
    crc = __builtin_bitreverse8(crc);
  }
  return crc;
}

constexpr std::array<uint16_t, 256> crc16_tablex1(std::bitset<16> polynomial) {
  std::array<uint16_t, 256> table{};
  for (uint16_t j = 0; j < 256; ++j) {
    uint16_t crc = 0;
    crc = static_cast<uint16_t>(j << 8);
    for (int k = 0; k < 8; ++k) {
      crc = (crc & 0x8000u) != 0u
                ? static_cast<uint16_t>(crc << 1) ^
                      static_cast<uint16_t>(polynomial.to_ulong())
                : static_cast<uint16_t>(crc << 1);
    }
    table[j] = crc;
  }
  return table;
}

constexpr uint16_t crc16(std::span<const uint8_t> data,
                         const std::array<uint16_t, 256> table,
                         bool refin = false, bool refout = false) {
  uint16_t crc = 0x0000;
  for (uint8_t byte : data) {
    if (refin) {
      byte = rbit8(byte);
    }
    crc = static_cast<uint16_t>((crc << 8) ^ table[(crc >> 8) ^ byte]);
  }
  if (refout) {
    crc = rbit16(crc);
  }
  return crc;
}

constexpr std::array<std::array<uint16_t, 256>, 2> crc16_tablex2(
    std::bitset<16> polynomial) {
  std::array<std::array<uint16_t, 256>, 2> table{};
  const uint16_t poly = static_cast<uint16_t>(polynomial.to_ulong() & 0xFFFFu);

  for (int i = 0; i < 2; ++i) {
    for (int j = 0; j < 256; ++j) {
      uint16_t crc = (i == 0)
                         ? static_cast<uint16_t>(static_cast<uint16_t>(j) << 8)
                         : table[0][j];
      for (int k = 0; k < 8; ++k) {
        crc = (crc & 0x8000u) ? static_cast<uint16_t>((crc << 1) ^ poly)
                              : static_cast<uint16_t>(crc << 1);
      }
      table[i][j] = crc;
    }
  }
  return table;
}

constexpr uint16_t crc16(std::span<const uint8_t> data,
                         const std::array<std::array<uint16_t, 256>, 2>& table,
                         bool refin = false, bool refout = false) {
  if (data.size() % 2 != 0) {
    throw std::invalid_argument("Data length must be even for this CRC16.");
  }
  uint16_t crc = 0x0000;
  for (size_t i = 0; i < data.size(); i += 2) {
    uint8_t byte1 = data[i];
    uint8_t byte2 = data[i + 1];
    if (refin) {
      byte1 = rbit8(byte1);
      byte2 = rbit8(byte2);
    }
    crc ^= static_cast<uint16_t>(byte1) << 8 ^ static_cast<uint16_t>(byte2);
    crc = table[1][(crc >> 8) & 0xFFu] ^ table[0][crc & 0xFFu];
  }
  if (refout) {
    crc = rbit16(crc);
  }
  return crc;
}

constexpr std::array<uint32_t, 256> crc32_tablex1(std::bitset<32> polynomial) {
  std::array<uint32_t, 256> table{};
  for (uint32_t j = 0; j < 256; ++j) {
    uint32_t crc = 0;
    crc = static_cast<uint32_t>(j << 24);
    for (int k = 0; k < 8; ++k) {
      crc = (crc & 0x80000000u) != 0u
                ? static_cast<uint32_t>(crc << 1) ^
                      static_cast<uint32_t>(polynomial.to_ulong())
                : static_cast<uint32_t>(crc << 1);
    }
    table[j] = crc;
  }
  return table;
}

constexpr uint32_t crc32(std::span<const uint8_t> data,
                         const std::array<uint32_t, 256> table,
                         bool refin = false, bool refout = false) {
  uint32_t crc = 0x00000000;
  for (uint8_t byte : data) {
    if (refin) {
      byte = rbit8(byte);
    }
    crc = static_cast<uint32_t>((crc << 8) ^ table[(crc >> 24) ^ byte]);
  }
  if (refout) {
    crc = rbit32(crc);
  }
  return crc;
}

constexpr std::array<std::array<uint32_t, 256>, 4> crc32_tablex4(
    std::bitset<32> polynomial) {
  std::array<std::array<uint32_t, 256>, 4> table{};
  const uint32_t poly =
      static_cast<uint32_t>(polynomial.to_ulong() & 0xFFFFFFFFu);

  for (int i = 0; i < 4; ++i) {
    for (int j = 0; j < 256; ++j) {
      uint32_t crc = (i == 0)
                         ? static_cast<uint32_t>(static_cast<uint32_t>(j) << 24)
                         : table[i - 1][j];
      for (int k = 0; k < 8; ++k) {
        crc = (crc & 0x80000000u) ? static_cast<uint32_t>((crc << 1) ^ poly)
                                  : static_cast<uint32_t>(crc << 1);
      }
      table[i][j] = crc;
    }
  }
  return table;
}
constexpr uint32_t crc32(std::span<const uint8_t> data,
                         const std::array<std::array<uint32_t, 256>, 4>& table,
                         bool refin = false, bool refout = false) {
  if (data.size() % 4 != 0) {
    throw std::invalid_argument(
        "Data length must be multiple of 4 for this CRC32.");
  }
  uint32_t crc = 0x00000000;
  for (size_t i = 0; i < data.size(); i += 4) {
    uint8_t byte1 = data[i];
    uint8_t byte2 = data[i + 1];
    uint8_t byte3 = data[i + 2];
    uint8_t byte4 = data[i + 3];
    if (refin) {
      byte1 = rbit8(byte1);
      byte2 = rbit8(byte2);
      byte3 = rbit8(byte3);
      byte4 = rbit8(byte4);
    }
    crc ^= static_cast<uint32_t>(byte1) << 24 ^
           static_cast<uint32_t>(byte2) << 16 ^
           static_cast<uint32_t>(byte3) << 8 ^ static_cast<uint32_t>(byte4);
    crc = table[3][(crc >> 24) & 0xFFu] ^ table[2][(crc >> 16) & 0xFFu] ^
          table[1][(crc >> 8) & 0xFFu] ^ table[0][crc & 0xFFu];
  }
  if (refout) {
    crc = rbit32(crc);
  }
  return crc;
}

void test_crc8(uint8_t poly, bool refin, bool refout) {
  auto data = std::vector<uint8_t>{0x12, 0x34, 0x56, 0x78, 0x9a,
                                   0xbc, 0xde, 0xf0, 0xb2};
  uint8_t result = crc8(data, poly, refin, refout);
  std::cout << "CRC8 Result: 0x" << std::uppercase << std::hex
            << static_cast<uint16_t>(result) << std::dec << "\n";
  uint8_t crc_using_table = crc8(data, crc8_table(poly), refin, refout);
  std::cout << "CRC8 Result: 0x" << std::uppercase << std::hex
            << static_cast<uint16_t>(crc_using_table) << std::dec << "\n";
};

void test_crc16(const std::vector<uint8_t>& data, uint16_t poly, bool refin,
                bool refout) {
  uint16_t result = crc16(data, poly, refin, refout);
  std::cout << "CRC16 Result: 0x" << std::uppercase << std::hex
            << static_cast<uint16_t>(result) << std::dec << "\n";
  uint16_t crc_using_table = crc16(data, crc16_tablex1(poly),  //
                                   refin, refout);
  std::cout << "CRC16 Result: 0x" << std::uppercase << std::hex
            << static_cast<uint16_t>(crc_using_table) << std::dec << "\n";
  uint16_t crc_using_tablex2 = crc16(data, crc16_tablex2(poly), refin, refout);
  std::cout << "CRC16 Result: 0x" << std::uppercase << std::hex
            << static_cast<uint16_t>(crc_using_tablex2) << std::dec << "\n";
}

void test_crc32(const std::vector<uint8_t>& data, uint32_t poly, bool refin,
                bool refout) {
  uint32_t result = crc32(data, poly, refin, refout);
  std::cout << "CRC32 Result: 0x" << std::uppercase << std::hex
            << static_cast<uint32_t>(result) << std::dec << "\n";
  uint32_t crc_using_table = crc32(data, crc32_tablex1(poly), refin, refout);
  std::cout << "CRC32 Result: 0x" << std::uppercase << std::hex
            << static_cast<uint32_t>(crc_using_table) << std::dec << "\n";
  uint32_t crc_using_tablex4 = crc32(data, crc32_tablex4(poly), refin, refout);
  std::cout << "CRC32 Result: 0x" << std::uppercase << std::hex
            << static_cast<uint32_t>(crc_using_tablex4) << std::dec << "\n";
}

int main() {
  test_crc8(/*poly=*/0x1D, /*refin=*/true, /*refout=*/true);
  test_crc16(std::vector<uint8_t>{0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc, 0xde,
                                  0xf0, 0xef, 0xf2},
             /*poly=*/0x8005, /*refin=*/true, /*refout=*/true);
  test_crc32(std::vector<uint8_t>{0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc, 0xde,
                                  0xf0, 0xFC, 0x85, 0x4d, 0x16},
             /*poly=*/0x8001801B,
             /*refin=*/true, /*refout=*/true);
  return 0;
}

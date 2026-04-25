module;
#include <cstdint>
#include <cstdio>
export module endian;

export bool isBigEndian();

export bool fwrite8(uint8_t val, FILE *file);
export bool fwrite16(uint16_t val, FILE *file);
export bool fwrite32(uint32_t val, FILE *file);

export bool fread8(uint8_t &val, FILE *file);
export bool fread16(uint16_t &val, FILE *file);
export bool fread32(uint32_t &val, FILE *file);

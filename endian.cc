module;

#include <cstdint>
#include <cstdio>
module endian;

bool isBigEndian()
{
    uint16_t i = 1; // 0x0001
    uint8_t *p = (uint8_t *)&i;
    return p[0] == 0; // 0x00
}

bool fwrite8(uint8_t val, FILE *file)
{
    return fwrite(&val, 1, 1, file);
}

bool fwrite16(uint16_t val, FILE *file)
{
    if (isBigEndian())
    {
        return fwrite(&val, 2, 1, file);
    }
    else
    {
        uint8_t aux[2];
        aux[0] = (val >> 8) & 0xff;
        aux[1] = val & 0xff;
        return (fwrite(aux, 1, 2, file) == 2);
    }
}

bool fwrite32(uint32_t val, FILE *file){
    if (isBigEndian())
    {
        return fwrite(&val, 4, 1, file);
    }
    else 
    {
        uint8_t aux[4];

        aux[0] = (val >> 24) & 0xff;
        aux[1] = (val >> 16) & 0xff;
        aux[2] = (val >> 8) & 0xff;
        aux[3] = val & 0xff;

        return (fwrite(aux, 1, 4, file) == 4);
    }
}

bool fwrite64(uint64_t val, FILE *file)
{
    if (isBigEndian())
    {
        return fwrite(&val, 8, 1, file);
    }
    else 
    {
        uint8_t aux[8];
        aux[0] = (val >> 56) & 0xff;
        aux[1] = (val >> 48) & 0xff;
        aux[2] = (val >> 40) & 0xff;
        aux[3] = (val >> 32) & 0xff;
        aux[4] = (val >> 24) & 0xff;
        aux[5] = (val >> 16) & 0xff;
        aux[6] = (val >> 8) & 0xff;
        aux[7] = val & 0xff;

        return (fwrite(aux, 1, 8, file) == 8);
    }
}

bool fread8(uint8_t &val, FILE *file)
{
    return fread(&val, 1, 1, file);
}

bool fread16(uint16_t &val, FILE *file)
{
    if (isBigEndian())
    {
        return fread(&val, 2, 1, file);
    }
    else 
    {
        uint8_t aux[2];
        size_t count = fread(aux, 1, 2, file);

        if (count != 2) return false;

        val = (aux[0] << 8) | aux[1];
        return true;
    }
}

bool fread32(uint32_t &val, FILE *file)
{
    if (isBigEndian())
    {
        return fread(&val, 4, 1, file);
    }
    else 
    {
        uint8_t aux[4];
        size_t count = fread(aux, 1, 4, file);
        if (count != 4) return false;

        val = (aux[0] << 24) | (aux[1] << 16) | (aux[2] << 8) | aux[3];
        return true;
    }
}

bool fread64(uint64_t &val, FILE *file)
{
    if (isBigEndian())
    {
        return fread(&val, 8, 1, file);
    }
    else 
    {
        uint8_t aux[8];
        size_t count = fread(aux, 1, 8, file);
        if (count != 8) return false;

        val = (static_cast<uint64_t>(aux[0]) << 56) |
              (static_cast<uint64_t>(aux[1]) << 48) |
              (static_cast<uint64_t>(aux[2]) << 40) |
              (static_cast<uint64_t>(aux[3]) << 32) |
              (static_cast<uint64_t>(aux[4]) << 24) |
              (static_cast<uint64_t>(aux[5]) << 16) |
              (static_cast<uint64_t>(aux[6]) << 8)  |
              (static_cast<uint64_t>(aux[7]));
        return true;
    }
}
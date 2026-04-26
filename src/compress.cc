module;

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <list>
#include <string>
#include <unordered_set>
#include <vector>

import bpe;
import endian;
module compress;

using namespace std;

struct BytePair
{
    uint8_t byte1;
    uint8_t byte2;
    int freq;
};

static void replaceBytes(
    uint8_t new_byte,
    uint8_t a,
    uint8_t b,
    list<uint8_t> &byte_block,
    vector<vector<int>> &byte_pairs,
    BytePair &best_byte_pair)
{
    if (byte_block.size() < 2) {
        return;
    }

    list<uint8_t>::iterator it1 = byte_block.begin();
    list<uint8_t>::iterator it2 = next(it1);
    list<uint8_t>::iterator it_prev;
    list<uint8_t>::iterator it_next;

    best_byte_pair.freq = 0;

    while (it2 != byte_block.end()) {
        if ((*it1 == a) && (*it2 == b)) {
            it_prev = (it1 == byte_block.begin()) ? byte_block.end() : prev(it1);
            it_next = next(it2);

            --byte_pairs[a][b];

            if (it_prev != byte_block.end()) {
                --byte_pairs[*it_prev][a];
                int freq = ++byte_pairs[*it_prev][new_byte];
                if (freq > best_byte_pair.freq) {
                    best_byte_pair.byte1 = *it_prev;
                    best_byte_pair.byte2 = new_byte;
                    best_byte_pair.freq = freq;
                }
            }

            if (it_next != byte_block.end()) {
                --byte_pairs[b][*it_next];
                int freq = ++byte_pairs[new_byte][*it_next];
                if (freq > best_byte_pair.freq) {
                    best_byte_pair.byte1 = new_byte;
                    best_byte_pair.byte2 = *it_next;
                    best_byte_pair.freq = freq;
                }
            }

            it1 = byte_block.erase(it1, it_next);
            it1 = byte_block.insert(it1, new_byte);
            it2 = next(it1);
        } else {
            ++it1;
            ++it2;
        }
    }
}

static void compressBlock(
    uint8_t *buffer,
    int len,
    list<uint8_t> &byte_block,
    vector<pair<uint8_t, uint16_t>> &dict)
{
    unordered_set<uint8_t> unused_bytes;
    unordered_set<uint8_t>::iterator it_set;
    vector<vector<int>> byte_pairs(256, vector<int>(256, 0));
    BytePair best_byte_pair = {};
    uint8_t byte;

    for (int i = 0; i < 256; ++i) {
        unused_bytes.emplace(i);
    }

    for (int i = 0; i < len; ++i) {
        byte_block.push_back(buffer[i]);

        it_set = unused_bytes.find(buffer[i]);
        if (it_set != unused_bytes.end()) {
            unused_bytes.erase(it_set);
        }

        if (i < (len - 1)) {
            int freq = ++byte_pairs[buffer[i]][buffer[i + 1]];

            if (freq > best_byte_pair.freq) {
                best_byte_pair.byte1 = buffer[i];
                best_byte_pair.byte2 = buffer[i + 1];
                best_byte_pair.freq = freq;
            }
        }
    }

    // Merge while the most common pair appears at least twice (standard BPE; was < 4, which
    // stops most textbook examples like "aaabdaaabac" after a single "aa" merge).
    while (!unused_bytes.empty()) {
        if (best_byte_pair.freq < 2) {
            break;
        }

        it_set = unused_bytes.begin();
        byte = *it_set;

        dict.push_back(make_pair(byte, (static_cast<uint16_t>(best_byte_pair.byte1) << 8) | best_byte_pair.byte2));

        replaceBytes(
            byte,
            best_byte_pair.byte1,
            best_byte_pair.byte2,
            byte_block,
            byte_pairs,
            best_byte_pair);

        unused_bytes.erase(it_set);
    }
}

// First merge is Z, then Y, then X, ... (textbook-style labels).
static std::string mergeLabelStr(std::size_t i)
{
    static const char letters[] = "ZYXWVUTSRQPONMLKJIHGFEDCBA";
    if (i < sizeof(letters) - 1) {
        return std::string(1, letters[i]);
    }
    return "M" + std::to_string(i);
}

static std::string expandForTrace(
    uint8_t b,
    const vector<pair<uint8_t, uint16_t>> &dict)
{
    for (std::size_t i = 0; i < dict.size(); ++i) {
        if (dict[i].first == b) {
            return mergeLabelStr(i);
        }
    }
    if (b >= 32 && b < 127) {
        return std::string(1, static_cast<char>(b));
    }
    char buf[8];
    std::snprintf(buf, sizeof(buf), "\\x%02x", b);
    return buf;
}

static void fprintBpeTrace(
    FILE *f,
    const vector<pair<uint8_t, uint16_t>> &dict,
    const list<uint8_t> &byte_block)
{
    for (std::size_t i = 0; i < dict.size(); ++i) {
        const uint16_t w = dict[i].second;
        const uint8_t hi = static_cast<uint8_t>((w >> 8) & 0xff);
        const uint8_t lo = static_cast<uint8_t>(w & 0xff);
        const std::string rhs = expandForTrace(hi, dict) + expandForTrace(lo, dict);
        std::fprintf(
            f,
            "%s = %s\n",
            mergeLabelStr(i).c_str(),
            rhs.c_str());
    }
    std::fputs("\n", f);
    for (uint8_t b : byte_block) {
        std::fputs(expandForTrace(b, dict).c_str(), f);
    }
    std::fputs("\n", f);
}

static int writeBlock(
    FILE *output,
    const list<uint8_t> &byte_block,
    const vector<pair<uint8_t, uint16_t>> &dict)
{
    const auto dict_sz = static_cast<uint8_t>(min(dict.size(), size_t{ 255U }));
    const int data_sz = static_cast<int>(byte_block.size());
    vector<uint8_t> buffer(static_cast<size_t>(data_sz));

    int block_sz = 3 + 3 * dict_sz + data_sz;

    fwrite8(dict_sz, output);

    for (int i = static_cast<int>(dict_sz) - 1; i >= 0; --i) {
        fwrite8(dict[static_cast<size_t>(i)].first, output);
        fwrite16(dict[static_cast<size_t>(i)].second, output);
    }

    fwrite16(static_cast<uint16_t>(data_sz), output);
    copy(byte_block.begin(), byte_block.end(), buffer.begin());
    ::fwrite(buffer.data(), 1, static_cast<size_t>(data_sz), output);
    return block_sz;
}

void compress(Config &config)
{
    if (config.block_sz < kMinBlockSize || config.block_sz > kMaxBlockSize) {
        fprintf(stderr, "Block size must be in [%d, %d].\n", kMinBlockSize, kMaxBlockSize);
        exit(1);
    }

    auto buffer = vector<uint8_t>(static_cast<size_t>(config.block_sz));
    size_t read_sz;

    FILE *input = fopen(config.input, "rb");
    if (input == NULL) {
        perror(config.input);
        exit(1);
    }

    FILE *output = nullptr;
    if (config.stdout_opt) {
        output = stdout;
    } else {
        if (config.output == nullptr) {
            fprintf(stderr, "No output file path (internal error).\n");
            fclose(input);
            exit(1);
        }
        output = fopen(config.output, "wb");
        if (output == NULL) {
            perror(config.output);
            fclose(input);
            exit(1);
        }
    }

    while ((read_sz = fread(buffer.data(), sizeof(uint8_t), static_cast<size_t>(config.block_sz), input)) != 0) {
        list<uint8_t> byte_block;
        vector<pair<uint8_t, uint16_t>> dict;
        compressBlock(buffer.data(), static_cast<int>(read_sz), byte_block, dict);
        if (config.verbose_opt) {
            fprintBpeTrace(stdout, dict, byte_block);
        }
        (void)writeBlock(output, byte_block, dict);
    }

    fclose(input);
    if (!config.stdout_opt) {
        fclose(output);
    }
}

module;

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <list>
#include <string>
#include <unordered_map>
#include <vector>

import bpe;
import endian;
module compress;

using namespace std;

struct BytePair
{
    uint16_t byte1;
    uint16_t byte2;
    int freq;
};

static inline uint32_t pairKey(uint16_t a, uint16_t b) noexcept
{
    return (static_cast<uint32_t>(a) << 16) | b;
}

static void replaceBytes(
    uint16_t new_byte,
    uint16_t a,
    uint16_t b,
    list<uint16_t> &byte_block,
    unordered_map<uint32_t, int> &byte_pairs,
    BytePair &best_byte_pair)
{
    if (byte_block.size() < 2) {
        return;
    }

    list<uint16_t>::iterator it1 = byte_block.begin();
    list<uint16_t>::iterator it2 = next(it1);
    list<uint16_t>::iterator it_prev;
    list<uint16_t>::iterator it_next;

    best_byte_pair.freq = 0;

    while (it2 != byte_block.end()) {
        if ((*it1 == a) && (*it2 == b)) {
            it_prev = (it1 == byte_block.begin()) ? byte_block.end() : prev(it1);
            it_next = next(it2);

            --byte_pairs[pairKey(a, b)];

            if (it_prev != byte_block.end()) {
                --byte_pairs[pairKey(*it_prev, a)];
                int freq = ++byte_pairs[pairKey(*it_prev, new_byte)];
                if (freq > best_byte_pair.freq) {
                    best_byte_pair.byte1 = *it_prev;
                    best_byte_pair.byte2 = new_byte;
                    best_byte_pair.freq = freq;
                }
            }

            if (it_next != byte_block.end()) {
                --byte_pairs[pairKey(b, *it_next)];
                int freq = ++byte_pairs[pairKey(new_byte, *it_next)];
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
    int vocab_size,
    list<uint16_t> &byte_block,
    vector<pair<uint16_t, uint32_t>> &dict)
{
    uint16_t nextID = 256;
    unordered_map<uint32_t, int> byte_pairs;
    BytePair best_byte_pair = {};

    for (int i = 0; i < len; ++i) {
        byte_block.push_back(static_cast<uint16_t>(buffer[i]));

        if (i < (len - 1)) {
            int freq = ++byte_pairs[pairKey(buffer[i], buffer[i + 1])];
            if (freq > best_byte_pair.freq) {
                best_byte_pair.byte1 = buffer[i];
                best_byte_pair.byte2 = buffer[i + 1];
                best_byte_pair.freq = freq;
            }
        }
    }

    while (nextID < static_cast<uint16_t>(vocab_size)) {
        if (best_byte_pair.freq < 2) {
            break;
        }

        uint16_t new_token = nextID++;

        dict.push_back({new_token,
            (static_cast<uint32_t>(best_byte_pair.byte1) << 16) | best_byte_pair.byte2});

        replaceBytes(
            new_token,
            best_byte_pair.byte1,
            best_byte_pair.byte2,
            byte_block,
            byte_pairs,
            best_byte_pair);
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
    uint16_t b,
    const vector<pair<uint16_t, uint32_t>> &dict)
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
    std::snprintf(buf, sizeof(buf), "\\x%04x", b);
    return buf;
}

static void fprintTokenTrace(
    FILE *f,
    const vector<pair<uint16_t, uint32_t>> &dict,
    const list<uint16_t> &byte_block)
{
    // Print vocab: id -> left_id right_id
    for (std::size_t i = 0; i < dict.size(); ++i) {
        const uint16_t id  = dict[i].first;
        const uint16_t hi  = static_cast<uint16_t>((dict[i].second >> 16) & 0xffff);
        const uint16_t lo  = static_cast<uint16_t>(dict[i].second & 0xffff);
        std::fprintf(f, "%u -> (%u, %u)\n", id, hi, lo);
    }
    std::fputs("\n", f);
    // Print final token sequence
    bool first = true;
    for (uint16_t t : byte_block) {
        if (!first) std::fputs(", ", f);
        std::fprintf(f, "%u", t);
        first = false;
    }
    std::fputs("\n", f);
}

static void fprintBpeTrace(
    FILE *f,
    const vector<pair<uint16_t, uint32_t>> &dict,
    const list<uint16_t> &byte_block)
{
    for (std::size_t i = 0; i < dict.size(); ++i) {
        const uint32_t w = dict[i].second;
        const uint16_t hi = static_cast<uint16_t>((w >> 16) & 0xffff);
        const uint16_t lo = static_cast<uint16_t>(w & 0xffff);
        const std::string rhs = expandForTrace(hi, dict) + expandForTrace(lo, dict);
        std::fprintf(f, "%s = %s\n", mergeLabelStr(i).c_str(), rhs.c_str());
    }

    std::fputs("\n", f);
    for (uint16_t b : byte_block) {
        std::fputs(expandForTrace(b, dict).c_str(), f);
    }
    std::fputs("\n", f);
}

static int writeBlock(
    FILE *output,
    const list<uint16_t> &byte_block,
    const vector<pair<uint16_t, uint32_t>> &dict)
{
    const auto dict_sz = static_cast<uint16_t>(dict.size());
    const int data_sz = static_cast<int>(byte_block.size());
    vector<uint16_t> buffer(static_cast<size_t>(data_sz));

    // Header: dict_sz(2) + per-entry(2+4) + data_sz(2) + data(2*data_sz)
    int block_sz = 2 + 6 * dict_sz + 2 + 2 * data_sz;

    fwrite16(dict_sz, output);

    for (int i = static_cast<int>(dict_sz) - 1; i >= 0; --i) {
        fwrite16(dict[static_cast<size_t>(i)].first, output);
        fwrite32(dict[static_cast<size_t>(i)].second, output);
    }

    fwrite16(static_cast<uint16_t>(data_sz), output);
    copy(byte_block.begin(), byte_block.end(), buffer.begin());
    ::fwrite(buffer.data(), sizeof(uint16_t), static_cast<size_t>(data_sz), output);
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
        list<uint16_t> byte_block;
        vector<pair<uint16_t, uint32_t>> dict;
        compressBlock(buffer.data(), static_cast<int>(read_sz), config.vocab_size, byte_block, dict);
        if (config.verbose_opt) {
            fprintBpeTrace(stdout, dict, byte_block);
        }
        if (config.tokens_opt) {
            fprintTokenTrace(stdout, dict, byte_block);
        }
        (void)writeBlock(output, byte_block, dict);
    }

    fclose(input);
    if (!config.stdout_opt) {
        fclose(output);
    }
}

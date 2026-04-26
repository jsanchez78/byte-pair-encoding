import bpe;
import compress;

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

int main(int argc, char *argv[])
{
    const char *path = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-v") == 0 || std::strcmp(argv[i], "--verbose") == 0) {
            continue;
        }
        if (std::strcmp(argv[i], "-t") == 0 || std::strcmp(argv[i], "--tokens") == 0) {
            continue;
        }
        if (argv[i][0] == '-') {
            std::fprintf(stderr, "Unknown option: %s\n", argv[i]);
            return 1;
        }
        if (path) {
            std::fprintf(
                stderr,
                "Usage: %s [-v|--verbose] <file>\n"
                "  Reads <file> and writes compressed data to <file>.bpe\n"
                "  -v: print BPE rules and the final token sequence to stdout\n",
                argv[0]);
            return 1;
        }
        path = argv[i];
    }

    if (path == nullptr) {
        std::fprintf(
            stderr,
            "Usage: %s [-v|--verbose] <file>\n"
            "  Reads <file> and writes compressed data to <file>.bpe\n"
            "  -v: print BPE rules and the final token sequence to stdout\n",
            argv[0]);
        return 1;
    }

    bool verbose = false;
    bool tokens  = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-v") == 0 || std::strcmp(argv[i], "--verbose") == 0)
            verbose = true;
        if (std::strcmp(argv[i], "-t") == 0 || std::strcmp(argv[i], "--tokens") == 0)
            tokens = true;
    }

    const std::string outpath = std::string(path) + ".bpe";
    const auto outlen = outpath.size();
    auto *const outp = new char[outlen + 1];
    std::memcpy(outp, outpath.c_str(), outlen + 1);

    Config config{};
    config.help_opt = false;
    config.compress_opt = true;
    config.decompress_opt = false;
    config.stdout_opt = false;
    config.block_sz_opt = false;
    config.verbose_opt = false;
    config.block_sz = kDefaultBlockSize;
    config.vocab_size = kDefaultVocabSize;
    config.input = const_cast<char *>(path);
    config.output = outp;
    config.verbose_opt = verbose;
    config.tokens_opt  = tokens;

    compress(config);

    delete[] outp;
    return 0;
}

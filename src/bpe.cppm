export module bpe;

export struct Config 
{
    bool help_opt;
    bool compress_opt;
    bool decompress_opt;
    bool stdout_opt;
    bool block_sz_opt;
    bool verbose_opt;
    bool tokens_opt;   // print numeric token IDs instead of symbolic trace
    int block_sz;
    int vocab_size;
    char *input;
    char *output;
};

export inline constexpr int kMinBlockSize = 100;
export inline constexpr int kMaxBlockSize = 65535;
export inline constexpr int kDefaultBlockSize = 8000;
export inline constexpr int kDefaultVocabSize = 1000;
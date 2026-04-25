export module bpe;

export struct Config 
{
    bool help_opt;
    bool compress_opt;
    bool decompress_opt;
    bool stdout_opt;
    bool block_sz_opt;
    bool verbose_opt;
    int block_sz;
    char *input;
    char *output;
};

export inline constexpr int kMinBlockSize = 100;
export inline constexpr int kMaxBlockSize = 65535;
export inline constexpr int kDefaultBlockSize = 8000;
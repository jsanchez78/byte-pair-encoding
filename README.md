# Simple Byte-pair encoding algorithm implemented in C++
[![License: MIT](https://img.shields.io/github/license/jsanchez78/byte-pair-encoding)](https://github.com/jsanchez78/byte-pair-encoding/blob/main/LICENSE)
[![C++ Standard](https://img.shields.io/badge/C%2B%2B-23-blue)](https://en.cppreference.com/w/cpp/23)

## Basic Usage

```sh
./scripts/build.sh
./build-ninja/bpe -v examples/example.txt
```

```
Z = aa
Y = Za
X = Yb

XdXac
```
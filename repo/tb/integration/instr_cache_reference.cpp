// Independent fetch oracle. Instruction bytes and the backing line response are
// constructed separately so a lane or offset error cannot cancel out.
#include "Vinstr_cache.h"

#include <array>
#include <cstdint>
#include <iostream>
#include <random>
#include <stdexcept>

namespace {
constexpr uint32_t base = 0xbfc00000;
using Image = std::array<uint8_t, 4096>;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

class FetchOracle {
    Vinstr_cache cache;
    Image bytes{};
    std::mt19937 random{1605};
    int refills = 0;

    void edge() {
        cache.clk = 1;
        cache.eval();
        cache.clk = 0;
        cache.eval();
    }

    uint32_t expected(uint32_t address) const {
        const unsigned i = address & 4095u;
        return uint32_t(bytes[i]) | (uint32_t(bytes[i+1]) << 8) |
               (uint32_t(bytes[i+2]) << 16) | (uint32_t(bytes[i+3]) << 24);
    }

    void fill(uint32_t line, unsigned wait) {
        for (unsigned i = 0; i < wait; ++i) {
            require(cache.ReadReq && cache.ReadAddr == line, "pending request changed");
            require(!cache.ICacheMiss, "miss counted before completion");
            edge();
        }
        for (unsigned w = 0; w < 4; ++w) {
            uint32_t data = 0;
            for (int b = 3; b >= 0; --b)
                data = (data << 8) | bytes[(line & 4095u) + 4*w + b];
            cache.ReadLine[w] = data;
        }
        cache.ReadDone = 1;
        cache.eval();
        require(cache.ReadReq && cache.ReadAddr == line, "request dropped before response");
        require(cache.ICacheMiss, "missing completion count");
        edge();
        cache.ReadDone = 0;
        cache.eval();
        require(!cache.ICacheMiss, "miss counted twice");
        ++refills;
    }

public:
    FetchOracle() {
        for (auto& byte : bytes) byte = static_cast<uint8_t>(random());
        cache.clk = 0;
        cache.A = base;
        cache.rst = 1;
        cache.ReadDone = 0;
        cache.eval();
        edge();
        cache.rst = 0;
        cache.eval();
    }

    bool fetch(uint32_t address) {
        cache.A = address;
        cache.eval();
        const bool missed = cache.ICacheBusyF;
        const uint32_t line = address & ~15u;
        if (missed) fill(line, random() % 13);
        require(!cache.ICacheBusyF && !cache.ReadReq, "fetch did not complete");
        require(cache.RD == expected(address), "fetched word disagrees with byte image");
        edge();
        return missed;
    }

    void run() {
        require(fetch(base), "first fetch after reset was a hit");
        for (unsigned i = 0; i < 16; i += 4)
            require(!fetch(base+i), "same-line hit stalled");

        // Move the PC to a different set while a read is pending.
        cache.A = base+0x120;
        cache.eval();
        edge();
        cache.A = base+0x354;
        cache.eval();
        fill(base+0x120, 6);
        require(fetch(base+0x354), "redirect's line was filled with older response");
        require(!fetch(base+0x12c), "abandoned fetch did not fill its original line");

        // Three independent tags in the same set, both hits and LRU eviction.
        require(fetch(base+0x400), "first competing tag hit");
        require(!fetch(base+4), "the original way was lost");
        require(fetch(base+0x800), "third competing tag hit");
        require(!fetch(base+8), "most recently used way was evicted");
        require(fetch(base+0x404), "least recently used way survived");

        for (unsigned offset = 0; offset < bytes.size(); offset += 4) fetch(base+offset);
        for (unsigned i = 0; i < 4096; ++i) fetch(base+4*(random()%1024));
        std::cout << "All 1024 words and 4096 random fetches matched; "
                  << refills << " completed line requests\n";
    }
};
}

int main() {
    try { FetchOracle oracle; oracle.run(); }
    catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}

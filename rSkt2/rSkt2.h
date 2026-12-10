#ifndef RSKT2_H
#define RSKT2_H

#include <valarray>

#include "BOBHash32.h"

template <int mem_kb>
class rSkt2
{
private:
    static constexpr int hll_width = 128;
    static constexpr int hll_bits = 5;

    static constexpr int hll_threshold = (1 << hll_bits) - 1;

    static constexpr int w = mem_kb * 1024 * 8 / 2 / (hll_width * hll_bits);

    // rSkt2
    uint8_t* rskt2_first[w]{};
    uint8_t* rskt2_second[w]{};

    BOBHash32* hash_index{};
    BOBHash32* hash_pos{};

    BOBHash32* hash128[4]{};
    uint64_t hash128_res[2]{};

    void str_hash128(const uint32_t src) {
        const uint64_t h0 = hash128[0]->run(reinterpret_cast<const char*>(&src), 4);
        const uint64_t h1 = hash128[1]->run(reinterpret_cast<const char*>(&src), 4);
        const uint64_t h2 = hash128[2]->run(reinterpret_cast<const char*>(&src), 4);
        const uint64_t h3 = hash128[3]->run(reinterpret_cast<const char*>(&src), 4);
        hash128_res[0] = (h0 << 32) | h1;
        hash128_res[1] = (h2 << 32) | h3;
    }

    uint32_t getbit(const uint32_t pos) const {
        if (pos < 64)
            return (hash128_res[0] >> (63 - pos)) & 1;
        else
            return (hash128_res[1] >> (127 - pos)) & 1;
    }

    static uint8_t loghash(uint32_t p) {
        uint8_t ret = 0;
        while ((p&0x00000001) == 1) {
            p >>= 1;
            ret++;
        }
        return min(ret + 1,hll_threshold);
    }

    static int estimate(const uint8_t* temp) {
        double res = 0;
        int zeros = 0;
        for (int i = 0; i < hll_width; i++) {
            res += 1.0 / static_cast<double>(1ULL << temp[i]);
            if (temp[i] == 0)zeros++;
        }

        constexpr double alpha_m = 0.7213 / (1.0 + 1.079 / hll_width);
        constexpr double alpha = alpha_m * hll_width * hll_width;
        double E = alpha / res;

        if (E <= 2.5 * hll_width && zeros > 0)
            E = hll_width * log(static_cast<double>(hll_width) / zeros);

        constexpr double pow2_32 = 4294967296;
        if (E > pow2_32 / 30){
            const double ratio = E / pow2_32;
            if (ratio >= 0.99) return INT_MAX;
            E = -pow2_32 * log(1.0 - ratio);
        }

        return static_cast<int>(E);
    }

public:
    rSkt2(){
        for(int i=0; i<w; i++){
            rskt2_first[i] = new uint8_t[hll_width]{};
            rskt2_second[i] = new uint8_t[hll_width]{};
        }

        hash_index = new BOBHash32(750);
        hash_pos = new BOBHash32(850);

        for (int i = 0; i < 4; i++)
            hash128[i] = new BOBHash32(1000 + i);
    }

    void insert(const uint32_t src, const uint32_t dst) {
        uint64_t edge = src;
        edge = (edge << 32) | dst;
        uint32_t hashval = hash_pos->run(reinterpret_cast<const char *>(&edge), 8);

        uint8_t tmplevel = loghash(hashval);
        uint32_t pos = (hashval * static_cast<uint64_t>(hll_width)) >> 32;

        uint32_t index = (hash_index->run(reinterpret_cast<const char *>(&src), 4) * static_cast<uint64_t>(w)) >> 32;

        str_hash128(src);
        if(getbit(pos))
            rskt2_first[index][pos] = max(rskt2_first[index][pos],tmplevel);
        else
            rskt2_second[index][pos] = max(rskt2_second[index][pos],tmplevel);
    }

    int query(const uint32_t src) {
        auto* temp1 = new uint8_t[hll_width]{};
        auto* temp2 = new uint8_t[hll_width]{};

        uint32_t index = (hash_index->run(reinterpret_cast<const char *>(&src), 4) * static_cast<uint64_t>(w)) >> 32;

        str_hash128(src);
        for(int i=0; i<hll_width; i++){
            if (getbit(i)){
                temp1[i] = rskt2_first[index][i];
                temp2[i] = rskt2_second[index][i];
            }
            else{
                temp1[i] = rskt2_second[index][i];
                temp2[i] = rskt2_first[index][i];
            }
        }

        return estimate(temp1) - estimate(temp2);
    }

    void merge(rSkt2* rskt2_merge) {
        for (int i = 0; i < w; i++)
            for (int j = 0; j < hll_width; j++) {
                rskt2_first[i][j] = max(rskt2_first[i][j], rskt2_merge->rskt2_first[i][j]);
                rskt2_second[i][j] = max(rskt2_second[i][j], rskt2_merge->rskt2_second[i][j]);
            }
        
    }

};

#endif
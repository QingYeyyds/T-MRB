#ifndef AROMA_H
#define AROMA_H

#include "BOBHash32.h"

template <int mem_kb>
class AROMA
{
private:
    static constexpr int M = 10000;
    static constexpr int w = mem_kb * 1024 * 8 / (32 + 32);

    uint32_t id[w]{};
    double hash[w]{};

    BOBHash32* hash_index{};
    BOBHash32* hash_val{};

public:
    AROMA() {
        for (int i = 0; i < w; i++)
            hash[i] = 1.0;

        hash_index = new BOBHash32(750);
        hash_val   = new BOBHash32(850);
    }

    void insert(const uint32_t src, const uint32_t dst) {
        const uint64_t edge = (static_cast<uint64_t>(src) << 32) | dst;

        const uint32_t h = (hash_val->run(reinterpret_cast<const char*>(&edge), 8) * static_cast<uint64_t>(M)) >> 32;
        const double val = static_cast<double>(h + 1) / static_cast<double>(M);

        const uint32_t index = (hash_index->run(reinterpret_cast<const char*>(&edge), 8) * static_cast<uint64_t>(w)) >> 32;
        if (val < hash[index]) {
            hash[index] = val;
            id[index] = src;
        }

    }

    void query_superspreader(const int threshold_ss, vector<pair<uint32_t, int>>& results) {
        unordered_map<uint32_t, int> src_count{};
        int filled = 0;
        double sum_hash = 0.0;

        for (int i = 0; i < w; i++) {
            sum_hash += hash[i];
            if (hash[i] < 1.0) {
                ++src_count[id[i]];
                filled++;
            }
        }

        if (filled == 0) return;

        const double V_hat = static_cast<double>(w) * static_cast<double>(w) / sum_hash;
        const double p_hat = static_cast<double>(filled) / V_hat;

        for (const auto& [src, count] : src_count) {
            const double estimated_dsts = static_cast<double>(count) / p_hat;
            if (estimated_dsts >= threshold_ss)
                results.emplace_back(src, static_cast<int>(estimated_dsts));
        }

    }

    void merge(AROMA* aroma_merge) {
        for (int i = 0; i < w; i++)
            if (aroma_merge->hash[i] < hash[i]) {
                id[i] = aroma_merge->id[i];
                hash[i] = aroma_merge->hash[i];
            }

    }

};

#endif
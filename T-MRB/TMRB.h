#ifndef TMRB_H
#define TMRB_H

#include <cmath>

#include "BOBHash32.h"

template <int hash_num, int mem_kb, double mem_ratio>
class TMRB
{
private:
    static constexpr int C = 10000;
    static constexpr double eps = 0.1;
    static constexpr double f_k = 0.6367;
    static constexpr double rho_max = 2.6744;
    static constexpr double b_exact = f_k / (eps * eps);
    static constexpr int mrb_b = static_cast<int>(b_exact) + (b_exact > static_cast<int>(b_exact) ? 1 : 0);
    static constexpr double b_last_exact = b_exact * 2.0;
    static constexpr int mrb_b_last = static_cast<int>(b_last_exact) + (b_last_exact > static_cast<int>(b_last_exact) ? 1 : 0);
    static constexpr int mrb_c = [] {
        constexpr double val = static_cast<double>(C) / (mrb_b * rho_max);
        int n = 0;
        double p = 1.0;
        while (p < val) { p *= 2.0; n++; }
        return 2 + n;
    }();
    static constexpr int mrb_bits = mrb_b * (mrb_c - 1) + mrb_b_last;

    int setmax{};
    int offsets[mrb_c+1]{};
    int segment[mrb_c]{};
    int w_tmrb[mrb_c]{};
    int w_kv{};

    // T-MRB
    uint8_t** tmrb[hash_num][mrb_c]{};
    uint32_t* key[hash_num]{};
    int16_t* vote[hash_num]{};

    unordered_set<uint32_t> keyset{};

    BOBHash32* hash[hash_num+1]{};

    static vector<int> solveOptimalN(const int M, const vector<int>& m) {
        const int d = static_cast<int>(m.size());

        vector<double> a(d);
        for (int i = 0; i < d - 1; ++i)
            a[i] = pow(2.0, i + 1);
        a[d - 1] = pow(2.0, d - 1);

        double S = 0.0;
        for (int i = 0; i < d; ++i)
            S += sqrt(m[i] / a[i]);

        vector<int> N(d);
        for (int i = 0; i < d; ++i)
            N[i] = static_cast<int>(M / (sqrt(m[i] * a[i]) * S));

        return N;
    }

    static uint8_t loghash(uint32_t p) {
        uint8_t ret = 0;
        while ((p&0x00000001) == 1) {
            p >>= 1;
            ret++;
        }
        return ret;
    }

    #define getbit(n,bmp) (bmp[(n>>3)]&(0x80>>(n&0x07)))

    #define setbit(n,bmp) {bmp[(n>>3)]|=(0x80>>(n&0x07));}

    #define andbit(bmp_dst,bmp_src,ii) {for(int internali=0;internali<segment[ii];internali++){bmp_dst[internali]&=bmp_src[internali];}}

    #define orbit(bmp_dst,bmp_src,ii) {for(int internali=0;internali<segment[ii];internali++){bmp_dst[internali]|=bmp_src[internali];}}

    static int countzerobits(const uint8_t* bmp, const uint32_t from, const uint32_t to) {
        int z=0;
        for(uint32_t j=from;j<to;j++)
            if(!getbit(j,bmp))
                z++;
        return z;
    }

    int estimate(const uint8_t* bmp) const {
        int z{}, base{};
        for(base=0; base<mrb_c-1; base++){
            z = countzerobits(bmp,offsets[base],offsets[base]+mrb_b);
            if(mrb_b-z <= setmax)
                break;
        }

        double temp = 0;
        int pos = base-1;
        for(int i=base; i<mrb_c-1; i++){
            z = countzerobits(bmp, offsets[i], offsets[i]+mrb_b);
            if (z == 0 || mrb_b-z > setmax) {
                pos = i;
                temp = 0;
            }
            else {
                temp += 1.0 * mrb_b * log(1.0*mrb_b/z);
            }
        }

        int factor = 1 << base;
        if (pos >= base)
            factor <<= (pos - base + 1);

        z = countzerobits(bmp, offsets[mrb_c-1], offsets[mrb_c-1]+mrb_b_last);
        if(z == 0)
            temp += 1.0 * mrb_b_last * log(1.0*mrb_b_last);
        else
            temp += 1.0 * mrb_b_last * log(1.0*mrb_b_last/z);
        return lround(factor * temp);
    }

public:
    TMRB(){
        if (mrb_b_last < mrb_b*2) {
            cout << "Not enough memory for last component: b=" << mrb_b << "  c=" << mrb_c << endl;
            exit(-1);
        }
        if (log(mrb_b)+log(2)*mrb_c>=32*log(2)) {
            cout << "Multiresolition bitmap too fine for 32 bit hash: b=" << mrb_b << "  c=" << mrb_c << endl;
            exit(-1);
        }
        if(log(mrb_b)+log(2)*mrb_c>27*log(2)){
            cout << "Unsafe DiscounterMRB for a 32 bit hash: b="<< mrb_b << "  c=" << mrb_c << endl;
            exit(-1);
        }

        constexpr double bitsetratio = 0.93105; //(1-1/exp(rhomax)) rhomax = 2.6744
        setmax = lround(mrb_b * bitsetratio + 0.5);

        for(int i=0; i<mrb_c; i++)
            offsets[i] = i*mrb_b;
        offsets[mrb_c] = offsets[mrb_c-1]+mrb_b_last;

        vector<int> m(mrb_c);
        for (int i = 0; i < mrb_c - 1; i++)
            m[i] = mrb_b;
        m[mrb_c - 1] = mrb_b_last;
        const vector<int> bucket_num = solveOptimalN(mem_kb * mem_ratio * 1024 * 8 / hash_num, m);

        for(int i=0; i<mrb_c-1; i++) {
            segment[i] = (mrb_b + 7) >> 3;
            w_tmrb[i] = bucket_num[i];
        }
        segment[mrb_c-1] = (mrb_b_last + 7) >> 3;
        w_tmrb[mrb_c-1] = bucket_num[mrb_c-1];

        w_kv = mem_kb * (1 - mem_ratio) * 1024 * 8 / hash_num / (32 + 16);

        for (int k=0; k<hash_num; k++) {
            for(int i=0; i<mrb_c; i++) {
                tmrb[k][i] = new uint8_t*[w_tmrb[i]];
                for(int j=0; j<w_tmrb[i]; j++)
                    tmrb[k][i][j] = new uint8_t[segment[i]]{};
            }
            key[k] = new uint32_t[w_kv]{};
            vote[k] = new int16_t[w_kv]{};
        }

        for (int i = 0; i < hash_num + 1; i++)
            hash[i] = new BOBHash32(750 + i);
    }

    void insert(const uint32_t src, const uint32_t dst) {
        uint64_t edge = src;
        edge = (edge << 32) | dst;
        uint32_t hashval = hash[hash_num]->run(reinterpret_cast<const char *>(&edge), 8);

        uint8_t tmplevel = loghash(hashval);
        uint32_t pos{};
        if(tmplevel < mrb_c-1){
            pos = (hashval * static_cast<uint64_t>(mrb_b)) >> 32;
        }
        else {
            pos = (hashval * static_cast<uint64_t>(mrb_b_last)) >> 32;
            tmplevel = mrb_c-1;
        }

        uint32_t index_tmrb{}, index_kv{};
        for (int i = 0; i < hash_num; i++) {
            hashval = hash[i]->run(reinterpret_cast<const char *>(&src), 4);
            index_tmrb = (hashval * static_cast<uint64_t>(w_tmrb[tmplevel])) >> 32;

            if (tmplevel == mrb_c - 1 && !getbit(pos,tmrb[i][tmplevel][index_tmrb])) {
                index_kv = (hashval * static_cast<uint64_t>(w_kv)) >> 32;
                if (key[i][index_kv] == src)
                    vote[i][index_kv] += 1;
                else {
                    vote[i][index_kv] -= 1;
                    if (vote[i][index_kv] <= 0) {
                        key[i][index_kv] = src;
                        vote[i][index_kv] = 1;
                    }
                }
            }

            setbit(pos,tmrb[i][tmplevel][index_tmrb])
        }

    }

    int query(const uint32_t src) {
        uint8_t* temp[mrb_c]{};
        for(int i=0; i<mrb_c; i++)
            temp[i] = new uint8_t[segment[i]];

        uint32_t hashvals[hash_num]{};
        for (int i = 0; i < hash_num; i++)
            hashvals[i] = hash[i]->run(reinterpret_cast<const char *>(&src), 4);

        uint32_t index_tmrb{};
        for (int i = 0; i < mrb_c; i++) {
            for (int j = 0; j < hash_num; j++) {
                index_tmrb = (hashvals[j] * static_cast<uint64_t>(w_tmrb[i])) >> 32;
                if (j == 0)
                    memcpy(temp[i], tmrb[j][i][index_tmrb], segment[i]);
                else
                    andbit(temp[i], tmrb[j][i][index_tmrb], i)
            }
        }

        auto* res = new uint8_t[(offsets[mrb_c]+7)>>3];
        int offset = 0;
        for (int i = 0; i < mrb_c; i++) {
            memcpy(res + offset, temp[i], segment[i]);
            offset += segment[i];
        }

        return estimate(res);
    }

    void query_superspreader(const int threshold_ss, vector<pair<uint32_t,int>> &results) {
        for (int i = 0; i < hash_num; i++)
            for (int j = 0; j < w_kv; j++)
                keyset.insert(key[i][j]);

        for (uint32_t src: keyset) {
            const int val = query(src);
            if (val >= threshold_ss)
                results.emplace_back(src, val);
        }

    }

    void merge(TMRB* tmrb_merge) {
        for (int i = 0; i < hash_num; i++) {
            for (int j = 0; j < mrb_c; j++)
                for (int k = 0; k < w_tmrb[j]; k++)
                    orbit(tmrb[i][j][k], tmrb_merge->tmrb[i][j][k], j)
            
            for (int j = 0; j < w_kv; j++)
                keyset.insert(tmrb_merge->key[i][j]);
        }

    }

    void reset_keyset() {
        keyset.clear();
    }

};

#endif
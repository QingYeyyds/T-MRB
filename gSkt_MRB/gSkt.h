#ifndef GSKT_H
#define GSKT_H

#include <valarray>

#include "BOBHash32.h"

template <int hash_num, int mem_kb>
class gSkt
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
    int segment{};

    static constexpr int w = mem_kb * 1024 * 8 / hash_num / mrb_bits;

    // gSkt
    uint8_t* gskt[hash_num][w]{};

    BOBHash32* hash[hash_num+1]{};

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
    gSkt(){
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

        segment = (offsets[mrb_c] + 7) >> 3;

        for(int i=0; i<hash_num; i++)
            for(int j=0; j<w; j++)
                gskt[i][j] = new uint8_t[segment]{};

        for (int i = 0; i < hash_num + 1; i++)
            hash[i] = new BOBHash32(i + 750);
    }

    void insert(const uint32_t src, const uint32_t dst) const {
        uint64_t edge = src;
        edge = (edge << 32) | dst;
        uint32_t hashval = hash[hash_num]->run(reinterpret_cast<const char *>(&edge), 8);

        uint8_t tmplevel = loghash(hashval);
        uint32_t pos{};
        if(tmplevel < mrb_c-1){
            pos = (hashval * static_cast<uint64_t>(mrb_b)) >> 32;
            pos += offsets[tmplevel];
        }
        else {
            pos = (hashval * static_cast<uint64_t>(mrb_b_last)) >> 32;
            pos += offsets[mrb_c-1];
        }

        uint32_t index{};
        for (int i = 0; i < hash_num; i++) {
            index = (hash[i]->run(reinterpret_cast<const char *>(&src), 4) * static_cast<uint64_t>(w)) >> 32;
            setbit(pos,gskt[i][index])
        }

    }

    int query(const uint32_t src) {
        int val = INT32_MAX;

        uint32_t index{};
        for (int i = 0; i < hash_num; i++) {
            index = (hash[i]->run(reinterpret_cast<const char *>(&src), 4) * static_cast<uint64_t>(w)) >> 32;
            val = min(val, estimate(gskt[i][index]));
        }

        return val;
    }

    void merge(gSkt* gskt_merge) {
        for (int i = 0; i < hash_num; i++)
            for (int j = 0; j < w; j++)
                for (int k = 0; k < segment; k++)
                    gskt[i][j][k] |= gskt_merge->gskt[i][j][k];
    }

};

#endif
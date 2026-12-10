#ifndef UTIL_H
#define UTIL_H

#include<bitset>
#include<unordered_map>
#include<unordered_set>
#include<vector>

#define MAX_INSERT_PACKAGES 10000000

class InputAdaptor
{
public:
    unordered_map<string, unordered_set<string>> ground_truth{};
    vector<pair<string, string>> insert_data{};

    InputAdaptor(const char* filename) {
        FILE* pf = fopen(filename, "rb");
        if (!pf) {
            cerr << filename << " not found." << endl;
            exit(-1);
        }

        insert_data.reserve(MAX_INSERT_PACKAGES);

        uint32_t src{}, dst{};
        int count = 0;
        while (count < MAX_INSERT_PACKAGES) {
            if (fread(&src, 4, 1, pf) != 1) break;
            if (fread(&dst, 4, 1, pf) != 1) break;

            string s = to_string(src);
            string d = to_string(dst);

            insert_data.emplace_back(s, d);
            ground_truth[s].insert(d);
            count++;
        }
        fclose(pf);

        size_t distinct = 0;
        for (auto& [k, v] : ground_truth) distinct += v.size();

        if (count == MAX_INSERT_PACKAGES)
            cout << "[Message] MAX_INSERT_PACKAGES" << endl;
        cout << "[Message] Read " << count << " items" << endl;
        cout << "[Message] Total distinct pairs: " << distinct << endl;
    }
};

struct IdSpread{
public:
    string flowID;
    uint32_t spread;   // spread means cardinality
    IdSpread(){}
    IdSpread(string str, uint32_t s){flowID = str; spread = s;}
};

bool IdSpreadComp(IdSpread& a, IdSpread& b){
    return a.spread > b.spread;
}

inline uint32_t get_one_num(uint8_t val){
    bitset<8> tmp(val);
    return tmp.count();
}

uint32_t get_leading_zeros(uint32_t bitstr){
    uint32_t tmp = 2147483648;   //1<<31
    for(size_t i = 0;i < 32;i++){
        if((bitstr & tmp) != 0)
            return i;
        tmp >>= 1;
    }
    return 32;
}

#endif
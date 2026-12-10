#ifndef DATA_H
#define DATA_H

#include <iostream>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace std;

#define MAX_INSERT_PACKAGES 10000000

class InputAdaptor
{
public:
    unordered_map<uint32_t, unordered_set<uint32_t>> ground_truth{};
    vector<pair<uint32_t, uint32_t>> insert_data{};
    int threshold_ss = 200;

    InputAdaptor(const char* filename) {
        FILE *pf = fopen(filename, "rb");
        if (!pf) {
            cerr << filename << " not found." << endl;
            exit(-1);
        }

        uint32_t src{}, dst{};
        int count = 0;
        while (count < MAX_INSERT_PACKAGES) {
            if (fread(&src, 4, 1, pf) != 1) break;
            if (fread(&dst, 4, 1, pf) != 1) break;

            insert_data.emplace_back(src, dst);
            ground_truth[src].insert(dst);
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

#endif
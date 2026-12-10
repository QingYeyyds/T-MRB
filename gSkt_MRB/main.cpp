#include "data.h"
#include "gSkt.h"


void test_gskt_single_point() {
    const auto filename = "your dataset";
    const auto* adaptor =  new InputAdaptor(filename);
    cout << endl;

    cout << "[Message] gSkt"<< endl;
    constexpr int cycle = 10;
    static constexpr int hash_num = 4;
    static constexpr int mem_kb = 200;
    auto *sketch = new gSkt<hash_num, mem_kb>();

    timespec dtime1{}, dtime2{};
    clock_gettime(CLOCK_MONOTONIC, &dtime1);
    for(const auto& it : adaptor->insert_data)
        sketch->insert(it.first,it.second);
    clock_gettime(CLOCK_MONOTONIC, &dtime2);
    const long long delay = (dtime2.tv_sec - dtime1.tv_sec) * 1000000000LL + (dtime2.tv_nsec - dtime1.tv_nsec);
    printf("[Message] Update throughput: %lf Mops\n", 1000 * static_cast<double>(adaptor->insert_data.size()) / static_cast<double>(delay));
    cout << endl;

    cout << "[Message] Cardinality Estimation" << endl;
    clock_gettime(CLOCK_MONOTONIC, &dtime1);
    for(int i=0; i<cycle; i++)
        for (const auto& it: adaptor->ground_truth)
            sketch->query(it.first);
    clock_gettime(CLOCK_MONOTONIC, &dtime2);
    double delay_dete = static_cast<double>(dtime2.tv_sec - dtime1.tv_sec) * 1000 + (dtime2.tv_nsec - dtime1.tv_nsec) / 1e6;
    delay_dete /= cycle;
    printf("[Message] Detection time: %.3f ms\n", delay_dete);

    double aae = 0, are = 0;
    for (const auto& it: adaptor->ground_truth) {
        const int real_val = static_cast<int>(it.second.size());
        const int query_val = sketch->query(it.first);
        aae += abs(real_val - query_val);
        are += 1.0 * abs(real_val - query_val) / real_val;
    }
    aae /= static_cast<double>(adaptor->ground_truth.size());
    are /= static_cast<double>(adaptor->ground_truth.size());
    cout << "[Message] AAE: " << aae << "\t ARE: " << are << endl;

    delete adaptor;
    delete sketch;
}


void test_gskt_network_wide() {
    const auto filename = "your dataset";
    const auto* adaptor =  new InputAdaptor(filename);
    cout << endl;

    cout << "[Message] gSkt"<< endl;
    constexpr int N = 10;
    static constexpr int hash_num = 4;
    static constexpr int mem_kb = 200;

    using SketchType = gSkt<hash_num, mem_kb>;
    vector<SketchType*> sketches(N);
    for (int i = 0; i < N; i++)
        sketches[i] = new SketchType();

    int node_idx = 0;
    for (const auto& it : adaptor->insert_data) {
        sketches[node_idx]->insert(it.first, it.second);
        node_idx = (node_idx + 1) % N;
    }

    for (int i = 1; i < N; i++)
        sketches[0]->merge(sketches[i]);

    SketchType* merged = sketches[0];

    cout << endl;

    cout << "[Message] Cardinality Estimation" << endl;
    double aae = 0, are = 0;
    for (const auto& it: adaptor->ground_truth) {
        const int real_val = static_cast<int>(it.second.size());
        const int query_val = merged->query(it.first);
        aae += abs(real_val - query_val);
        are += 1.0 * abs(real_val - query_val) / real_val;
    }
    aae /= static_cast<double>(adaptor->ground_truth.size());
    are /= static_cast<double>(adaptor->ground_truth.size());
    cout << "[Message] AAE: " << aae << "\t ARE: " << are;

    delete adaptor;
    for (int i = 0; i < N; i++)
        delete sketches[i];
}


int main() {
    cout << "Single-Point Measurement" << endl;
    test_gskt_single_point();
    // cout << endl;
    //
    // cout << "Network-Wide Measurement" << endl;
    // test_gskt_network_wide();

    return 0;
}

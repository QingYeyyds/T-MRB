#include "data.h"
#include "TMRB.h"


void test_tmrb_single_point() {
    const auto filename = "your dataset";
    const auto* adaptor =  new InputAdaptor(filename);
    cout << endl;

    cout << "[Message] T-MRB" << endl;
    constexpr int cycle = 10;
    static constexpr int hash_num = 4;
    static constexpr int mem_kb = 200;
    static constexpr double mem_ratio = 0.95;
    auto *sketch = new TMRB<hash_num, mem_kb, mem_ratio>();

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
    cout << endl;

    cout << "[Message] Super-Spreader Detection" << endl;
    vector<pair<uint32_t, int>> results{};
    clock_gettime(CLOCK_MONOTONIC, &dtime1);
    for(int i=0; i<cycle; i++){
        results.clear();
        sketch->query_superspreader(adaptor->threshold_ss, results);
    }
    clock_gettime(CLOCK_MONOTONIC, &dtime2);
    delay_dete = static_cast<double>(dtime2.tv_sec - dtime1.tv_sec) * 1000 + (dtime2.tv_nsec - dtime1.tv_nsec) / 1e6;
    delay_dete /= cycle;
    printf("[Message] Detection time: %.3f ms\n",delay_dete);

    double f1 = 0, precision = 0, recall = 0, aae_ss = 0, are_ss = 0;
    int tp = 0, cnt = 0;
    for (const auto& it : adaptor->ground_truth) {
        const int real_val = static_cast<int>(it.second.size());
        if(real_val >= adaptor->threshold_ss) {
            cnt++;
            for(const auto& result : results)
                if(result.first == it.first) {
                    tp++;
                    const int query_val = result.second;
                    aae_ss += abs(query_val - real_val);
                    are_ss += 1.0 * abs(query_val - real_val) / real_val;
                    break;
                }
        }
    }
    precision = 1.0 * tp / static_cast<int>(results.size());
    recall = 1.0 * tp / cnt;
    f1 = 2 * precision * recall / (precision + recall);
    aae_ss = aae_ss / tp;
    are_ss = are_ss / tp;
    cout << "[Message] Total " << cnt << " super-spreaders, detect " << tp << endl;
    cout << "[Message] F1: " << f1 << "\t Precision: " << precision << "\t Recall: " << recall << "\t AAE: " << aae_ss << "\t ARE: " << are_ss << endl;

    delete adaptor;
    delete sketch;
}


void test_tmrb_network_wide() {
    const auto filename = "your dataset";
    const auto* adaptor =  new InputAdaptor(filename);
    cout << endl;

    cout << "[Message] T-MRB" << endl;
    constexpr int N = 10;
    static constexpr int hash_num = 4;
    static constexpr int mem_kb = 200;
    static constexpr double mem_ratio = 0.95;

    using SketchType = TMRB<hash_num, mem_kb, mem_ratio>;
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
    cout << "[Message] AAE: " << aae << "\t ARE: " << are << endl;
    cout << endl;

    cout << "[Message] Super-Spreader Detection" << endl;
    vector<pair<uint32_t, int>> results{};
    merged->query_superspreader(adaptor->threshold_ss, results);

    double f1 = 0, precision = 0, recall = 0, aae_ss = 0, are_ss = 0;
    int tp = 0, cnt = 0;
    for (const auto& it : adaptor->ground_truth) {
        const int real_val = static_cast<int>(it.second.size());
        if(real_val >= adaptor->threshold_ss) {
            cnt++;
            for(const auto& result : results)
                if(result.first == it.first) {
                    tp++;
                    const int query_val = result.second;
                    aae_ss += abs(query_val - real_val);
                    are_ss += 1.0 * abs(query_val - real_val) / real_val;
                    break;
                }
        }
    }
    precision = 1.0 * tp / static_cast<int>(results.size());
    recall = 1.0 * tp / cnt;
    f1 = 2 * precision * recall / (precision + recall);
    aae_ss = aae_ss / tp;
    are_ss = are_ss / tp;
    cout << "[Message] Total " << cnt << " super-spreaders, detect " << tp << endl;
    cout << "[Message] F1: " << f1 << "\t Precision: " << precision << "\t Recall: " << recall << "\t AAE: " << aae_ss << "\t ARE: " << are_ss;

    delete adaptor;
    for (int i = 0; i < N; i++)
        delete sketches[i];
}


int main() {
    cout << "Single-Point Measurement" << endl;
    test_tmrb_single_point();
    cout << endl;

    cout << "Network-Wide Measurement" << endl;
    test_tmrb_network_wide();

    return 0;
}

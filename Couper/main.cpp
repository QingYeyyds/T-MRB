#include "Couper.h"

int main() {
    const auto filename = "your dataset";
    const auto* adaptor =  new InputAdaptor(filename);
    cout << endl;

    cout << "Couper"<< endl;
    constexpr int cycle = 10;
    static constexpr int mem_kb = 1250;
    Couper Couper(mem_kb, 0.6); // MultiResBitmap已被修改

    timespec dtime1{}, dtime2{};
    clock_gettime(CLOCK_MONOTONIC, &dtime1);
    for(const auto& it : adaptor->insert_data)
        Couper.process_packet(it.first, it.second);
    clock_gettime(CLOCK_MONOTONIC, &dtime2);
    const long long delay = (dtime2.tv_sec - dtime1.tv_sec) * 1000000000LL + (dtime2.tv_nsec - dtime1.tv_nsec);
    printf("[Message] Update throughput: %lf Mops\n", 1000 * static_cast<double>(adaptor->insert_data.size()) / static_cast<double>(delay));
    cout << endl;

    cout << "[Message] Cardinality Estimation" << endl;
    clock_gettime(CLOCK_MONOTONIC, &dtime1);
    for(int i=0; i<cycle; i++) {
        for (const auto& it: adaptor->ground_truth)
            Couper.get_flow_cardinality(it.first);
    }
    clock_gettime(CLOCK_MONOTONIC, &dtime2);
    double delay_dete = static_cast<double>(dtime2.tv_sec - dtime1.tv_sec) * 1000 + (dtime2.tv_nsec - dtime1.tv_nsec) / 1e6;
    delay_dete /= cycle;
    printf("[Message] Detection time: %.3f ms\n", delay_dete);

    double aae = 0, are = 0;
    for (const auto& it: adaptor->ground_truth) {
        const int real_val = static_cast<int>(it.second.size());
        const int query_val = static_cast<int>(Couper.get_flow_cardinality(it.first));
        aae += abs(real_val - query_val);
        are += 1.0 * abs(real_val - query_val) / real_val;
    }
    aae /= static_cast<double>(adaptor->ground_truth.size());
    are /= static_cast<double>(adaptor->ground_truth.size());
    cout << "[Message] AAE: " << aae << "\t ARE: " << are;

    delete adaptor;

    return 0;
}

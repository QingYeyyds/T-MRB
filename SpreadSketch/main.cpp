#include "spreadsketch.cpp"
#include "inputadaptor.cpp"
#include "datatypes.h"
#include <fstream>
#include <iomanip>


void test_spreadsketch_single_point() {

    // Configure parameters
    // pcap traces
    const char* filename = "your dataset";
    // buffer size
    unsigned long long buf_size = 500000000;
    // Superspreader threshold
    double thresh = 0.001;
    // SpreadSketch parameters
    int lgn = 32;
    int cmdepth = 4;
    int cmwidth{};
    // int b = 79;
    // int c = 3;
    // int memory = 438;


    // gkj
    int C = 10000;
    double eps = 0.1;
    double f_k = 0.6367;
    double rho_max = 2.6744;
    double b_exact = f_k / (eps * eps);
    int b = static_cast<int>(b_exact) + (b_exact > static_cast<int>(b_exact) ? 1 : 0);
    double b_last_exact = b_exact * 2.0;
    int b_last = static_cast<int>(b_last_exact) + (b_last_exact > static_cast<int>(b_last_exact) ? 1 : 0);
    int c = [C,b,rho_max] {
        const double val = static_cast<double>(C) / (b * rho_max);
        int n = 0;
        double p = 1.0;
        while (p < val) { p *= 2.0; n++; }
        return 2 + n;
    }();
    int memory = b * (c - 1) + b_last;
    //gkj


    int mem_kb = 200;
    cmwidth = mem_kb*1024*8/cmdepth/(memory+lgn+8);
    ifstream tracefiles(filename);
    if (!tracefiles.is_open()) {
        cout << "Error opening file" << endl;
        exit(-1);
    }

#ifdef HH
    //number of filter units in HP-Filter
    int len = 2048;
    unsigned mask = 0;
    if (len && (!(len & (len-1))) != 0) {
        mask = (unsigned)(len-1);
    } else {
        std::cout << "[Error] len should be power of 2" << std::endl;
        return -1;
    }
#endif


    // Result array
    double f1 = 0, precision = 0, recall = 0, aae = 0, are = 0;

        auto* adaptor =  new InputAdaptor(filename, buf_size);
        // Get the ground truth
        mymap ground;
        edgeset sum;
        edge_tp t;
        adaptor->Reset();
        while(adaptor->GetNext(&t) == 1) {
            sum.insert(t);
            ground[t.src_ip].insert(t.dst_ip);
        }

        // Calculate the threshold value
//        int threshold = int(thresh * (int)sum.size());
        int threshold = 200;
        std::cout << "[Message] Total distinct paris: " << sum.size() << "  threshold=" << threshold<< std::endl;

        // Create sketch
#ifdef HH
        DetectorSS *sketch = new DetectorSS(cmdepth, cmwidth, lgn, b, c, memory, len, mask);
#else
        auto *sketch = new DetectorSS(cmdepth, cmwidth, lgn, b, c, memory);
#endif

        // Update sketch
        int datasize = (int)adaptor->GetDataSize();
        adaptor->Reset();
    timespec dtime1{}, dtime2{};
    long long delay;
    clock_gettime(CLOCK_MONOTONIC, &dtime1);
        while(adaptor->GetNext(&t) == 1) {
            sketch->Update(t.src_ip, t.dst_ip, 1);
        }
    clock_gettime(CLOCK_MONOTONIC, &dtime2);
    delay = (long long)(dtime2.tv_sec - dtime1.tv_sec) * 1000000000LL + (dtime2.tv_nsec - dtime1.tv_nsec);
    printf("[Message] Update throughput: %lf Mops\n",(double)(1000)*(double)(datasize)/(double)delay);

        // Query the result
        myvector results;
    clock_gettime(CLOCK_MONOTONIC, &dtime1);
    for(int i=0; i<10; i++){
        results.clear();
        sketch->Query(threshold, results);
    }
    clock_gettime(CLOCK_MONOTONIC, &dtime2);
    double delay_temp = double(dtime2.tv_sec - dtime1.tv_sec) * 1000 + (dtime2.tv_nsec - dtime1.tv_nsec) / 1e6;
    delay_temp /= 10;
    printf("[Message] Detection time: %.3f ms\n",delay_temp);

        // Calculate accuracy
        int tp = 0, cnt = 0;
        for (auto & it : ground) {
            if (it.second.size() >= threshold) {
                cnt++;
                int truth = (int) it.second.size();
                for (auto & result : results) {
                    if (result.first == it.first) {
                        aae += abs((int)result.second - truth)*1.0;
                        are += abs((int)result.second - truth)*1.0/truth;
                        tp++;
                    }
                }
            }
        }
        std::cout << "[Message] Total " << cnt << " superspreaders, detect " << tp << std::endl;
        precision = tp*1.0/(int)results.size();
        recall = tp*1.0/cnt;
        f1 = 2*precision*recall/(precision+recall);
        aae = aae/tp;
        are = are/tp;

        cout<<"[Message] F1: "<<f1<<"\t Precision: "<<precision<<"\t Recall: "<<recall<<"\t AAE: "<<aae<<"\t ARE: "<<are << endl;

        delete sketch;
        delete adaptor;
}


void test_spreadsketch_network_wide() {

    // Configure parameters
    // pcap traces
    const char* filename = "your dataset";
    // buffer size
    unsigned long long buf_size = 500000000;
    // Superspreader threshold
    double thresh = 0.001;
    // SpreadSketch parameters
    int lgn = 32;
    int cmdepth = 4;
    int cmwidth{};
    // int b = 79;
    // int c = 3;
    // int memory = 438;


    // gkj
    int C = 10000;
    double eps = 0.1;
    double f_k = 0.6367;
    double rho_max = 2.6744;
    double b_exact = f_k / (eps * eps);
    int b = static_cast<int>(b_exact) + (b_exact > static_cast<int>(b_exact) ? 1 : 0);
    double b_last_exact = b_exact * 2.0;
    int b_last = static_cast<int>(b_last_exact) + (b_last_exact > static_cast<int>(b_last_exact) ? 1 : 0);
    int c = [C,b,rho_max] {
        const double val = static_cast<double>(C) / (b * rho_max);
        int n = 0;
        double p = 1.0;
        while (p < val) { p *= 2.0; n++; }
        return 2 + n;
    }();
    int memory = b * (c - 1) + b_last;
    //gkj


    int mem_kb = 200;
    cmwidth = mem_kb*1024*8/cmdepth/(memory+lgn+8);
    ifstream tracefiles(filename);
    if (!tracefiles.is_open()) {
        cout << "Error opening file" << endl;
        exit(-1);
    }

#ifdef HH
    //number of filter units in HP-Filter
    int len = 2048;
    unsigned mask = 0;
    if (len && (!(len & (len-1))) != 0) {
        mask = (unsigned)(len-1);
    } else {
        std::cout << "[Error] len should be power of 2" << std::endl;
        return -1;
    }
#endif


    // Result array
    double f1 = 0, precision = 0, recall = 0, aae = 0, are = 0;

        auto* adaptor =  new InputAdaptor(filename, buf_size);
        // Get the ground truth
        mymap ground;
        edgeset sum;
        edge_tp t;
        adaptor->Reset();
        while(adaptor->GetNext(&t) == 1) {
            sum.insert(t);
            ground[t.src_ip].insert(t.dst_ip);
        }

        // Calculate the threshold value
//        int threshold = int(thresh * (int)sum.size());
        int threshold = 200;
        std::cout << "[Message] Total distinct paris: " << sum.size() << "  threshold=" << threshold<< std::endl;

        // Create sketch
#ifdef HH
        DetectorSS *sketch = new DetectorSS(cmdepth, cmwidth, lgn, b, c, memory, len, mask);
#else
        constexpr int N = 10;
        vector<DetectorSS*> sketches(N);
        for (int i = 0; i < N; i++)
            sketches[i] = new DetectorSS(cmdepth, cmwidth, lgn, b, c, memory);
#endif

        // Update sketch
        adaptor->Reset();
        int node_idx = 0;
        while(adaptor->GetNext(&t) == 1) {
            sketches[node_idx]->Update(t.src_ip, t.dst_ip, 1);
            node_idx = (node_idx + 1) % N;
        }

        for (int i = 1; i < N; i++)
            sketches[0]->Merge(sketches[i]);

        auto* merged = sketches[0];

        // Query the result
        myvector results;
        results.clear();
        merged->Query(threshold, results);

        // Calculate accuracy
        int tp = 0, cnt = 0;
        for (auto & it : ground) {
            if (it.second.size() >= threshold) {
                cnt++;
                int truth = (int) it.second.size();
                for (auto & result : results) {
                    if (result.first == it.first) {
                        aae += abs((int)result.second - truth)*1.0;
                        are += abs((int)result.second - truth)*1.0/truth;
                        tp++;
                    }
                }
            }
        }
        std::cout << "[Message] Total " << cnt << " superspreaders, detect " << tp << std::endl;
        precision = tp*1.0/(int)results.size();
        recall = tp*1.0/cnt;
        f1 = 2*precision*recall/(precision+recall);
        aae = aae/tp;
        are = are/tp;

        cout<<"[Message] F1: "<<f1<<"\t Precision: "<<precision<<"\t Recall: "<<recall<<"\t AAE: "<<aae<<"\t ARE: "<<are;

    for (int i = 0; i < N; i++)
        delete sketches[i];
    delete adaptor;
}


int main() {
    cout << "Single-Point Measurement" << endl;
    test_spreadsketch_single_point();
    // cout << endl;

    // cout << "Network-Wide Measurement" << endl;
    // test_spreadsketch_network_wide();

    return 0;
}

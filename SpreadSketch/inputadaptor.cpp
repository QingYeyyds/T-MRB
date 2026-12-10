#include "inputadaptor.h"
#include <iostream>
#include <string>
#include <algorithm>
#include <cassert>

using namespace std;

#define MAX_INSERT_PACKAGES 10000000

InputAdaptor::InputAdaptor(const char* filename, uint64_t buffersize) {
    data = (adaptor_t*)calloc(1, sizeof(adaptor_t));
    data->databuffer = (unsigned char*)calloc(buffersize, sizeof(unsigned char));
    data->ptr = data->databuffer;
    data->cnt = 0;
    data->cur = 0;
    unsigned char* p = data->databuffer;

    FILE *pf = fopen(filename, "rb");
    if (!pf) {
        cerr << filename << " not found." << endl;
        exit(-1);
    }

    uint32_t src{}, dst{};
    while (data->cnt < MAX_INSERT_PACKAGES) {
        if (fread(&src, 4, 1, pf) != 1) break;
        if (fread(&dst, 4, 1, pf) != 1) break;

        if (p+sizeof(edge_tp) < data->databuffer + buffersize) {
            memcpy(p, &src, sizeof(uint32_t));
            memcpy(p+sizeof(uint32_t), &dst, sizeof(uint32_t));
            p += sizeof(uint8_t)*8;
            data->cnt++;
        }
        else {
            break;
        }
    }
    fclose(pf);

    if (data->cnt == MAX_INSERT_PACKAGES)
        cout << "[Message] MAX_INSERT_PACKAGES" << endl;
    cout << "[Message] Read " << data->cnt << " items" << endl;
}

InputAdaptor::~InputAdaptor() {
    free(data->databuffer);
    free(data);
}

int InputAdaptor::GetNext(edge_tp* t) {
    if (data->cur >= data->cnt) {
        return -1;
    }
    t->src_ip = *((uint32_t*)data->ptr);
    t->dst_ip = *((uint32_t*)(data->ptr+4));
    data->cur++;
    data->ptr += 8;
    return 1;
}

void InputAdaptor::Reset() {
    data->cur = 0;
    data->ptr = data->databuffer;
}

uint64_t InputAdaptor::GetDataSize() {
    return data->cnt;
}
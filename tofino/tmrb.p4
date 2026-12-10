#include <core.p4>
#include <tna.p4>

#include "common/headers.p4"
#include "common/util.p4"

#define TMRB_B 64
#define TMRB_B_LAST 128
#define TMRB_KV_SIZE 512

#define TMRB_L0_WIDTH 4096
#define TMRB_L1_WIDTH 2048
#define TMRB_L2_WIDTH 2048
#define TMRB_L3_WIDTH 1024
#define TMRB_L4_WIDTH 1024
#define TMRB_L5_WIDTH 512
#define TMRB_L6_WIDTH 512
#define TMRB_L7_WIDTH 256

#define TMRB_L0_BITS 262144
#define TMRB_L1_BITS 131072
#define TMRB_L2_BITS 131072
#define TMRB_L3_BITS 65536
#define TMRB_L4_BITS 65536
#define TMRB_L5_BITS 32768
#define TMRB_L6_BITS 32768
#define TMRB_L7_BITS 32768

#define FLOW_KEY { hdr.ipv4.src_addr }
#define EDGE_KEY { hdr.ipv4.src_addr, hdr.ipv4.dst_addr }

struct tmrb_kv_t {
    bit<32> key;
    bit<32> vote;
}

struct tmrb_metadata_t {
    bit<32> edge_hash;
    bit<32> flow_hash0;
    bit<32> flow_hash1;
    bit<8> level_tag;
    bit<32> l0_slot0;
    bit<32> l1_slot0;
    bit<32> l2_slot0;
    bit<32> l3_slot0;
    bit<32> l4_slot0;
    bit<32> l5_slot0;
    bit<32> l6_slot0;
    bit<32> l7_slot0;
    bit<32> l0_slot1;
    bit<32> l1_slot1;
    bit<32> l2_slot1;
    bit<32> l3_slot1;
    bit<32> l4_slot1;
    bit<32> l5_slot1;
    bit<32> l6_slot1;
    bit<32> l7_slot1;
    bit<32> kv_slot0;
    bit<32> kv_slot1;

    bit<1> old_bit0;
    bit<1> old_bit1;
}

struct metadata_t {
    tmrb_metadata_t tmrb;
}

parser SwitchIngressParser(
        packet_in pkt,
        out header_t hdr,
        out metadata_t ig_md,
        out ingress_intrinsic_metadata_t ig_intr_md) {
    TofinoIngressParser() tofino_parser;

    state start {
        tofino_parser.apply(pkt, ig_intr_md);
        transition parse_ethernet;
    }

    state parse_ethernet {
        pkt.extract(hdr.ethernet);
        transition select(hdr.ethernet.ether_type) {
            ETHERTYPE_IPV4 : parse_ipv4;
            ETHERTYPE_ARP  : parse_arp;
            ETHERTYPE_VLAN : parse_vlan;
            default : accept;
        }
    }

    state parse_vlan {
        pkt.extract(hdr.vlan_tag);
        transition select(hdr.vlan_tag.ether_type) {
            ETHERTYPE_IPV4 : parse_ipv4;
            ETHERTYPE_ARP  : parse_arp;
            default : accept;
        }
    }

    state parse_ipv4 {
        pkt.extract(hdr.ipv4);
        transition select(hdr.ipv4.protocol) {
            IP_PROTOCOLS_TCP  : parse_tcp;
            IP_PROTOCOLS_UDP  : parse_udp;
            IP_PROTOCOLS_ICMP : parse_icmp;
            default : accept;
        }
    }

    state parse_arp {
        pkt.extract(hdr.arp);
        transition accept;
    }

    state parse_tcp {
        pkt.extract(hdr.tcp);
        transition accept;
    }

    state parse_udp {
        pkt.extract(hdr.udp);
        transition accept;
    }

    state parse_icmp {
        pkt.extract(hdr.icmp);
        transition accept;
    }
}

control SwitchIngressDeparser(
        packet_out pkt,
        inout header_t hdr,
        in metadata_t ig_md,
        in ingress_intrinsic_metadata_for_deparser_t ig_dprsr_md) {
    apply {
        pkt.emit(hdr);
    }
}

control SwitchIngress(
        inout header_t hdr,
        inout metadata_t ig_md,
        in ingress_intrinsic_metadata_t ig_intr_md,
        in ingress_intrinsic_metadata_from_parser_t ig_prsr_md,
        inout ingress_intrinsic_metadata_for_deparser_t ig_dprsr_md,
        inout ingress_intrinsic_metadata_for_tm_t ig_tm_md) {

    Register<bit<1>, _>(TMRB_L0_BITS, 0) tmrb0_l0;
    Register<bit<1>, _>(TMRB_L1_BITS, 0) tmrb0_l1;
    Register<bit<1>, _>(TMRB_L2_BITS, 0) tmrb0_l2;
    Register<bit<1>, _>(TMRB_L3_BITS, 0) tmrb0_l3;
    Register<bit<1>, _>(TMRB_L4_BITS, 0) tmrb0_l4;
    Register<bit<1>, _>(TMRB_L5_BITS, 0) tmrb0_l5;
    Register<bit<1>, _>(TMRB_L6_BITS, 0) tmrb0_l6;
    Register<bit<1>, _>(TMRB_L7_BITS, 0) tmrb0_l7;

    Register<bit<1>, _>(TMRB_L0_BITS, 0) tmrb1_l0;
    Register<bit<1>, _>(TMRB_L1_BITS, 0) tmrb1_l1;
    Register<bit<1>, _>(TMRB_L2_BITS, 0) tmrb1_l2;
    Register<bit<1>, _>(TMRB_L3_BITS, 0) tmrb1_l3;
    Register<bit<1>, _>(TMRB_L4_BITS, 0) tmrb1_l4;
    Register<bit<1>, _>(TMRB_L5_BITS, 0) tmrb1_l5;
    Register<bit<1>, _>(TMRB_L6_BITS, 0) tmrb1_l6;
    Register<bit<1>, _>(TMRB_L7_BITS, 0) tmrb1_l7;

    RegisterAction<bit<1>, _, void>(tmrb0_l0) tmrb0_l0_set = {
        void apply(inout bit<1> val) {
            val = 1;
        }
    };

    RegisterAction<bit<1>, _, void>(tmrb0_l1) tmrb0_l1_set = {
        void apply(inout bit<1> val) {
            val = 1;
        }
    };

    RegisterAction<bit<1>, _, void>(tmrb0_l2) tmrb0_l2_set = {
        void apply(inout bit<1> val) {
            val = 1;
        }
    };

    RegisterAction<bit<1>, _, void>(tmrb0_l3) tmrb0_l3_set = {
        void apply(inout bit<1> val) {
            val = 1;
        }
    };

    RegisterAction<bit<1>, _, void>(tmrb0_l4) tmrb0_l4_set = {
        void apply(inout bit<1> val) {
            val = 1;
        }
    };

    RegisterAction<bit<1>, _, void>(tmrb0_l5) tmrb0_l5_set = {
        void apply(inout bit<1> val) {
            val = 1;
        }
    };

    RegisterAction<bit<1>, _, void>(tmrb0_l6) tmrb0_l6_set = {
        void apply(inout bit<1> val) {
            val = 1;
        }
    };

    RegisterAction<bit<1>, _, bit<1>>(tmrb0_l7) tmrb0_l7_set = {
        void apply(inout bit<1> val, out bit<1> old) {
            old = val;
            val = 1;
        }
    };

    RegisterAction<bit<1>, _, void>(tmrb1_l0) tmrb1_l0_set = {
        void apply(inout bit<1> val) {
            val = 1;
        }
    };

    RegisterAction<bit<1>, _, void>(tmrb1_l1) tmrb1_l1_set = {
        void apply(inout bit<1> val) {
            val = 1;
        }
    };

    RegisterAction<bit<1>, _, void>(tmrb1_l2) tmrb1_l2_set = {
        void apply(inout bit<1> val) {
            val = 1;
        }
    };

    RegisterAction<bit<1>, _, void>(tmrb1_l3) tmrb1_l3_set = {
        void apply(inout bit<1> val) {
            val = 1;
        }
    };

    RegisterAction<bit<1>, _, void>(tmrb1_l4) tmrb1_l4_set = {
        void apply(inout bit<1> val) {
            val = 1;
        }
    };

    RegisterAction<bit<1>, _, void>(tmrb1_l5) tmrb1_l5_set = {
        void apply(inout bit<1> val) {
            val = 1;
        }
    };

    RegisterAction<bit<1>, _, void>(tmrb1_l6) tmrb1_l6_set = {
        void apply(inout bit<1> val) {
            val = 1;
        }
    };

    RegisterAction<bit<1>, _, bit<1>>(tmrb1_l7) tmrb1_l7_set = {
        void apply(inout bit<1> val, out bit<1> old) {
            old = val;
            val = 1;
        }
    };

    Register<tmrb_kv_t, _>(TMRB_KV_SIZE) tmrb_kv0;
    Register<tmrb_kv_t, _>(TMRB_KV_SIZE) tmrb_kv1;

    RegisterAction<tmrb_kv_t, _, void>(tmrb_kv0) tmrb_kv0_update = {
        void apply(inout tmrb_kv_t data) {
            if (data.vote == 32w0 || data.key == hdr.ipv4.src_addr) {
                data.key = hdr.ipv4.src_addr;
                data.vote = data.vote + 32w1;
            }
            else {
                data.vote = data.vote - 32w1;
            }
        }
    };

    RegisterAction<tmrb_kv_t, _, void>(tmrb_kv1) tmrb_kv1_update = {
        void apply(inout tmrb_kv_t data) {
            if (data.vote == 32w0 || data.key == hdr.ipv4.src_addr) {
                data.key = hdr.ipv4.src_addr;
                data.vote = data.vote + 32w1;
            }
            else {
                data.vote = data.vote - 32w1;
            }
        }
    };

    CRCPolynomial<bit<32>>(32w0x04c11db7, true, false, false, 32w0xffffffff, 32w0xffffffff) poly_edge;
    CRCPolynomial<bit<32>>(32w0x1edc6f41, true, false, false, 32w0xffffffff, 32w0xffffffff) poly_flow0;
    CRCPolynomial<bit<32>>(32w0x741b8cd7, true, false, false, 32w0xffffffff, 32w0xffffffff) poly_flow1;

    Hash<bit<32>>(HashAlgorithm_t.CUSTOM, poly_edge) hash_edge;
    Hash<bit<32>>(HashAlgorithm_t.CUSTOM, poly_flow0) hash_flow0;
    Hash<bit<32>>(HashAlgorithm_t.CUSTOM, poly_flow1) hash_flow1;

    action tmrb_compute_edge_hash() {
        ig_md.tmrb.edge_hash = hash_edge.get(EDGE_KEY);
    }

    action tmrb_compute_flow_hash0() {
        ig_md.tmrb.flow_hash0 = hash_flow0.get(FLOW_KEY);
    }

    action tmrb_compute_flow_hash1() {
        ig_md.tmrb.flow_hash1 = hash_flow1.get(FLOW_KEY);
    }

    apply {
        if (hdr.ipv4.isValid()) {
            tmrb_compute_edge_hash();

            ig_md.tmrb.level_tag = 8w7;
            if ((ig_md.tmrb.edge_hash & 32w0x00000001) == 32w0x00000000) {
                ig_md.tmrb.level_tag = 8w0;
            } else if ((ig_md.tmrb.edge_hash & 32w0x00000003) == 32w0x00000001) {
                ig_md.tmrb.level_tag = 8w1;
            } else if ((ig_md.tmrb.edge_hash & 32w0x00000007) == 32w0x00000003) {
                ig_md.tmrb.level_tag = 8w2;
            } else if ((ig_md.tmrb.edge_hash & 32w0x0000000f) == 32w0x00000007) {
                ig_md.tmrb.level_tag = 8w3;
            } else if ((ig_md.tmrb.edge_hash & 32w0x0000001f) == 32w0x0000000f) {
                ig_md.tmrb.level_tag = 8w4;
            } else if ((ig_md.tmrb.edge_hash & 32w0x0000003f) == 32w0x0000001f) {
                ig_md.tmrb.level_tag = 8w5;
            } else if ((ig_md.tmrb.edge_hash & 32w0x0000007f) == 32w0x0000003f) {
                ig_md.tmrb.level_tag = 8w6;
            }

            tmrb_compute_flow_hash0();
            tmrb_compute_flow_hash1();

            ig_md.tmrb.l0_slot0 = 32w0;
            ig_md.tmrb.l0_slot0[17:6] = ig_md.tmrb.flow_hash0[31:20];
            ig_md.tmrb.l0_slot0[5:0] = ig_md.tmrb.edge_hash[31:26];

            ig_md.tmrb.l1_slot0 = 32w0;
            ig_md.tmrb.l1_slot0[16:6] = ig_md.tmrb.flow_hash0[31:21];
            ig_md.tmrb.l1_slot0[5:0] = ig_md.tmrb.edge_hash[31:26];

            ig_md.tmrb.l2_slot0 = 32w0;
            ig_md.tmrb.l2_slot0[16:6] = ig_md.tmrb.flow_hash0[31:21];
            ig_md.tmrb.l2_slot0[5:0] = ig_md.tmrb.edge_hash[31:26];

            ig_md.tmrb.l3_slot0 = 32w0;
            ig_md.tmrb.l3_slot0[15:6] = ig_md.tmrb.flow_hash0[31:22];
            ig_md.tmrb.l3_slot0[5:0] = ig_md.tmrb.edge_hash[31:26];

            ig_md.tmrb.l4_slot0 = 32w0;
            ig_md.tmrb.l4_slot0[15:6] = ig_md.tmrb.flow_hash0[31:22];
            ig_md.tmrb.l4_slot0[5:0] = ig_md.tmrb.edge_hash[31:26];

            ig_md.tmrb.l5_slot0 = 32w0;
            ig_md.tmrb.l5_slot0[14:6] = ig_md.tmrb.flow_hash0[31:23];
            ig_md.tmrb.l5_slot0[5:0] = ig_md.tmrb.edge_hash[31:26];

            ig_md.tmrb.l6_slot0 = 32w0;
            ig_md.tmrb.l6_slot0[14:6] = ig_md.tmrb.flow_hash0[31:23];
            ig_md.tmrb.l6_slot0[5:0] = ig_md.tmrb.edge_hash[31:26];

            ig_md.tmrb.l7_slot0 = 32w0;
            ig_md.tmrb.l7_slot0[14:7] = ig_md.tmrb.flow_hash0[31:24];
            ig_md.tmrb.l7_slot0[6:0] = ig_md.tmrb.edge_hash[31:25];

            ig_md.tmrb.l0_slot1 = 32w0;
            ig_md.tmrb.l0_slot1[17:6] = ig_md.tmrb.flow_hash1[31:20];
            ig_md.tmrb.l0_slot1[5:0] = ig_md.tmrb.edge_hash[31:26];

            ig_md.tmrb.l1_slot1 = 32w0;
            ig_md.tmrb.l1_slot1[16:6] = ig_md.tmrb.flow_hash1[31:21];
            ig_md.tmrb.l1_slot1[5:0] = ig_md.tmrb.edge_hash[31:26];

            ig_md.tmrb.l2_slot1 = 32w0;
            ig_md.tmrb.l2_slot1[16:6] = ig_md.tmrb.flow_hash1[31:21];
            ig_md.tmrb.l2_slot1[5:0] = ig_md.tmrb.edge_hash[31:26];

            ig_md.tmrb.l3_slot1 = 32w0;
            ig_md.tmrb.l3_slot1[15:6] = ig_md.tmrb.flow_hash1[31:22];
            ig_md.tmrb.l3_slot1[5:0] = ig_md.tmrb.edge_hash[31:26];

            ig_md.tmrb.l4_slot1 = 32w0;
            ig_md.tmrb.l4_slot1[15:6] = ig_md.tmrb.flow_hash1[31:22];
            ig_md.tmrb.l4_slot1[5:0] = ig_md.tmrb.edge_hash[31:26];

            ig_md.tmrb.l5_slot1 = 32w0;
            ig_md.tmrb.l5_slot1[14:6] = ig_md.tmrb.flow_hash1[31:23];
            ig_md.tmrb.l5_slot1[5:0] = ig_md.tmrb.edge_hash[31:26];

            ig_md.tmrb.l6_slot1 = 32w0;
            ig_md.tmrb.l6_slot1[14:6] = ig_md.tmrb.flow_hash1[31:23];
            ig_md.tmrb.l6_slot1[5:0] = ig_md.tmrb.edge_hash[31:26];

            ig_md.tmrb.l7_slot1 = 32w0;
            ig_md.tmrb.l7_slot1[14:7] = ig_md.tmrb.flow_hash1[31:24];
            ig_md.tmrb.l7_slot1[6:0] = ig_md.tmrb.edge_hash[31:25];

            ig_md.tmrb.kv_slot0 = 32w0;
            ig_md.tmrb.kv_slot0[8:0] = ig_md.tmrb.flow_hash0[31:23];

            ig_md.tmrb.kv_slot1 = 32w0;
            ig_md.tmrb.kv_slot1[8:0] = ig_md.tmrb.flow_hash1[31:23];

            if (ig_md.tmrb.level_tag == 8w0) {
                tmrb0_l0_set.execute(ig_md.tmrb.l0_slot0);
            }
            if (ig_md.tmrb.level_tag == 8w0) {
                tmrb1_l0_set.execute(ig_md.tmrb.l0_slot1);
            }
            if (ig_md.tmrb.level_tag == 8w1) {
                tmrb0_l1_set.execute(ig_md.tmrb.l1_slot0);
            }
            if (ig_md.tmrb.level_tag == 8w1) {
                tmrb1_l1_set.execute(ig_md.tmrb.l1_slot1);
            }
            if (ig_md.tmrb.level_tag == 8w2) {
                tmrb0_l2_set.execute(ig_md.tmrb.l2_slot0);
            }
            if (ig_md.tmrb.level_tag == 8w2) {
                tmrb1_l2_set.execute(ig_md.tmrb.l2_slot1);
            }
            if (ig_md.tmrb.level_tag == 8w3) {
                tmrb0_l3_set.execute(ig_md.tmrb.l3_slot0);
            }
            if (ig_md.tmrb.level_tag == 8w3) {
                tmrb1_l3_set.execute(ig_md.tmrb.l3_slot1);
            }
            if (ig_md.tmrb.level_tag == 8w4) {
                tmrb0_l4_set.execute(ig_md.tmrb.l4_slot0);
            }
            if (ig_md.tmrb.level_tag == 8w4) {
                tmrb1_l4_set.execute(ig_md.tmrb.l4_slot1);
            }
            if (ig_md.tmrb.level_tag == 8w5) {
                tmrb0_l5_set.execute(ig_md.tmrb.l5_slot0);
            }
            if (ig_md.tmrb.level_tag == 8w5) {
                tmrb1_l5_set.execute(ig_md.tmrb.l5_slot1);
            }
            if (ig_md.tmrb.level_tag == 8w6) {
                tmrb0_l6_set.execute(ig_md.tmrb.l6_slot0);
            }
            if (ig_md.tmrb.level_tag == 8w6) {
                tmrb1_l6_set.execute(ig_md.tmrb.l6_slot1);
            }
            if (ig_md.tmrb.level_tag == 8w7) {
                ig_md.tmrb.old_bit0 = tmrb0_l7_set.execute(ig_md.tmrb.l7_slot0);
            }
            if (ig_md.tmrb.level_tag == 8w7) {
                ig_md.tmrb.old_bit1 = tmrb1_l7_set.execute(ig_md.tmrb.l7_slot1);
            }
            if (ig_md.tmrb.level_tag == 8w7) {
                if (ig_md.tmrb.old_bit0 == 1w0) {
                    tmrb_kv0_update.execute(ig_md.tmrb.kv_slot0);
                }
            }
            if (ig_md.tmrb.level_tag == 8w7) {
                if (ig_md.tmrb.old_bit1 == 1w0) {
                    tmrb_kv1_update.execute(ig_md.tmrb.kv_slot1);
                }
            }
        }
    }
}

Pipeline(SwitchIngressParser(),
         SwitchIngress(),
         SwitchIngressDeparser(),
         EmptyEgressParser(),
         EmptyEgress(),
         EmptyEgressDeparser()) pipe;

Switch(pipe) main;


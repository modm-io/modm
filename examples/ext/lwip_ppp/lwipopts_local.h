#pragma once
#define MEM_SIZE                (8 * 1024)
#define PBUF_POOL_SIZE          8
#define MEMP_NUM_TCP_PCB        6
// PPP over serial as server: no authentication, assigns the peer address
#define PPP_SUPPORT             1
#define PPPOS_SUPPORT           1
#define PPP_SERVER              1
#define PPP_IPV4_SUPPORT        1
#define VJ_SUPPORT              0
#define PPP_NOTIFY_PHASE        0

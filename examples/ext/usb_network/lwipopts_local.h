#pragma once
#define MEM_SIZE                (8 * 1024)
#define PBUF_POOL_SIZE          8
#define MEMP_NUM_TCP_PCB        8
#define MEMP_NUM_TCP_SEG        32
#define LWIP_SINGLE_NETIF       1
// Let the DHCP server receive requests from 0.0.0.0 to 255.255.255.255
#define LWIP_IP_ACCEPT_UDP_PORT(port) ((port) == PP_NTOHS(67))
// Zeroconf: link-local IPv4 and IPv6 addresses and the mDNS responder
#define LWIP_IPV6               1
#define LWIP_AUTOIP             1
#define LWIP_IGMP               1
#define LWIP_MDNS_RESPONDER     1
#define LWIP_NUM_NETIF_CLIENT_DATA 2
#define LWIP_NETIF_EXT_STATUS_CALLBACK 1
#define MDNS_MAX_SERVICES       1
#define MEMP_NUM_SYS_TIMEOUT    (LWIP_NUM_SYS_TIMEOUT_INTERNAL + 8)

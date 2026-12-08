// Only so dados.c compiles; getifaddrs() returns nothing on Windows.
#ifndef NV_WIN_PACKET_H
#define NV_WIN_PACKET_H
#define AF_PACKET 0x7ffe
struct sockaddr_ll { unsigned short sll_family; unsigned char sll_halen, sll_addr[8]; };
#endif

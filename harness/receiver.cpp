#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <iostream>

int main() {
    const int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        std::perror("socket");
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(9000);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (::bind(fd, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::perror("bind");
        ::close(fd);
        return 1;
    }

    uint8_t buf[2048];
    sockaddr_in peer{};
    socklen_t peer_len = sizeof(peer);
    const ssize_t n = ::recvfrom(
        fd, buf, sizeof(buf), 0,
        reinterpret_cast<sockaddr*>(&peer), &peer_len
    );
    if (n < 0) {
        std::perror("recvfrom");
        ::close(fd);
        return 1;
    }

    std::cout << "Received " << n << " bytes\n";
    ::close(fd);
    return 0;
}
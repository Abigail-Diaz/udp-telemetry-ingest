#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <chrono>
#include <thread>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <cerrno>

int main()
{
    const int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0)
    {
        std::perror("socket");
        return 1;
    }

    // Unblock recvfrom every 200ms when no packets arrive
    timeval tv{};
    tv.tv_sec = 0;
    tv.tv_usec = 200000;
    if (::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0)
    {
        std::perror("setsockopt(SO_RCVTIMEO)");
        ::close(fd);
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(9000);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (::bind(fd, reinterpret_cast<const sockaddr *>(&addr), sizeof(addr)) < 0)
    {
        std::perror("bind");
        ::close(fd);
        return 1;
    }

    uint8_t buf[2048];
    sockaddr_in peer{};
    socklen_t peer_len = sizeof(peer);

    std::atomic<bool> receiving{true};

    long int count = 0;

    // Continue to receive packets
    std::thread t1([&]()
                   {
        while(receiving)
        {
            peer_len = sizeof(peer);

            const ssize_t n = ::recvfrom(
                fd, buf, sizeof(buf), 0,
                reinterpret_cast<sockaddr *>(&peer), &peer_len);
            
            if (n < 0)
                
            {

                if (errno == EAGAIN || errno == EWOULDBLOCK)
                    {
                        continue; // No packet within 200ms; loop back and check `receiving`
                    }
                std::perror("recvfrom");
                break;
            }

            count++;
        } });

    // Close connection after 10 seconds
    std::this_thread::sleep_for(std::chrono::milliseconds(10000));
    receiving = false;

    t1.join();

    ::close(fd);

    std::cout << "Received " << count << " packages in total. \n";
    return 0;
}

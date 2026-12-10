#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <chrono>
#include <thread>
#include <atomic>
#include <cstdint>
#include <csignal>
#include <cstdio>
#include <iostream>
#include <cerrno>
#include <charconv>
#include <string_view>

namespace
{
    volatile sig_atomic_t g_stop = 0;

    void handle_stop_signal(int /*sig*/)
    {
        g_stop = 1;
    }
} // namespace

int get_parsed_port(int argc, char *argv[])
{
    int port = 9000; // Default port if --port isn't passed

    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];

        if (arg == "--port")
        {
            // 1. Check if the port value argument is missing
            if (i + 1 >= argc)
            {
                std::cerr << "Error: --port requires a value.\n";
                return -1;
            }

            const char *val = argv[++i];
            char *end = nullptr;
            errno = 0;

            // 2. Parse strictly as a base-10 integer (no trailing garbage allowed)
            long parsed = std::strtol(val, &end, 10);

            // 3. Validate conversion success, full string match, and valid port range
            if (val[0] == '\0' || *end != '\0' || errno == ERANGE || parsed < 1 || parsed > 65535)
            {
                std::cerr << "Error: Invalid port '" << val << "'. Must be 1-65535.\n";
                return -1;
            }
            port = static_cast<int>(parsed);
        }
    }
    return port;
}

int main(int argc, char *argv[])
{
    std::signal(SIGINT, handle_stop_signal);
    std::signal(SIGTERM, handle_stop_signal);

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
    // Obtain port number
    int port = get_parsed_port(argc, argv);
    if (port == -1)
    {
        return 2; // Exit main with code 2 on bad value
    }
    std::cerr << "Starting server on port " << port << "...\n";

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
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
                if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
                    {
                        continue; // No packet within 200ms; loop back and check `receiving`
                    }
                std::perror("recvfrom");
                break;
            }

            count++;
        } });

    // Exit early on Ctrl+C / SIGTERM
    while (g_stop == 0)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    receiving = false;

    t1.join();

    ::close(fd);

    std::cout << "{\"received\": " << count << "}\n";
    return 0;
}

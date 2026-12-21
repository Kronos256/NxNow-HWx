#pragma once

// Linux (Knulli): the Wi-Fi link and its signal, read from the kernel's
// nl80211 interface as "iw dev <name> link" does. Knulli's kernel has no
// /proc/net/wireless, and its Wi-Fi interface may be named "rename_wlan0".
// One request of a few hundred bytes, answered in well under a millisecond.

#include <dirent.h>
#include <linux/genetlink.h>
#include <linux/netlink.h>
#include <linux/nl80211.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace nxnow::linux_wifi
{

struct Link
{
    std::string name;  // empty: no Wi-Fi interface is up
    int signal_dbm = 0; // 0: unknown
};

namespace detail
{

inline std::string FirstLine(const std::string& path)
{
    std::ifstream file(path);
    std::string line;
    std::getline(file, line);
    return line;
}

// A generic netlink socket with a short wait: a missing answer only costs
// the signal bars, never the interface.
class Socket
{
  public:
    Socket()
    {
        fd_ = socket(AF_NETLINK, SOCK_RAW | SOCK_CLOEXEC, NETLINK_GENERIC);
        if (fd_ < 0)
            return;
        timeval wait {0, 200000};
        setsockopt(fd_, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof(wait));
        sockaddr_nl local {};
        local.nl_family = AF_NETLINK;
        if (bind(fd_, reinterpret_cast<sockaddr*>(&local), sizeof(local)) != 0)
        {
            close(fd_);
            fd_ = -1;
        }
    }
    ~Socket()
    {
        if (fd_ >= 0)
            close(fd_);
    }
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;
    bool ok() const { return fd_ >= 0; }

    // One request: family, flags, command, then attributes added with Put().
    void Begin(uint16_t family, uint16_t flags, uint8_t command)
    {
        message_.assign(NLMSG_HDRLEN + GENL_HDRLEN, 0);
        auto* header = reinterpret_cast<nlmsghdr*>(message_.data());
        header->nlmsg_type = family;
        header->nlmsg_flags = static_cast<uint16_t>(NLM_F_REQUEST | flags);
        header->nlmsg_seq = ++sequence_;
        auto* generic = reinterpret_cast<genlmsghdr*>(message_.data() + NLMSG_HDRLEN);
        generic->cmd = command;
        generic->version = 1;
    }
    void Put(uint16_t type, const void* data, std::size_t size)
    {
        const std::size_t start = message_.size();
        message_.resize(start + NLA_ALIGN(NLA_HDRLEN + size), 0);
        auto* attribute = reinterpret_cast<nlattr*>(message_.data() + start);
        attribute->nla_type = type;
        attribute->nla_len = static_cast<uint16_t>(NLA_HDRLEN + size);
        std::memcpy(message_.data() + start + NLA_HDRLEN, data, size);
    }
    bool Send()
    {
        reinterpret_cast<nlmsghdr*>(message_.data())->nlmsg_len = static_cast<uint32_t>(message_.size());
        sockaddr_nl kernel {};
        kernel.nl_family = AF_NETLINK;
        return sendto(fd_, message_.data(), message_.size(), 0, reinterpret_cast<sockaddr*>(&kernel),
                      sizeof(kernel)) == static_cast<ssize_t>(message_.size());
    }
    // Each answer's attributes go to visit(attributes, length) until the
    // kernel says it is done; false on an error or no answer.
    template <typename Visit>
    bool Receive(Visit visit)
    {
        std::vector<char> buffer(16384);
        for (int reads = 0; reads < 16; ++reads)
        {
            const ssize_t length = recv(fd_, buffer.data(), buffer.size(), 0);
            if (length <= 0)
                return false;
            unsigned int remaining = static_cast<unsigned int>(length);
            for (auto* header = reinterpret_cast<nlmsghdr*>(buffer.data()); NLMSG_OK(header, remaining);
                 header = NLMSG_NEXT(header, remaining))
            {
                if (header->nlmsg_seq != sequence_)
                    continue;
                if (header->nlmsg_type == NLMSG_DONE)
                    return true;
                if (header->nlmsg_type == NLMSG_ERROR)
                    return reinterpret_cast<nlmsgerr*>(NLMSG_DATA(header))->error == 0;
                const auto* payload = static_cast<const char*>(NLMSG_DATA(header)) + GENL_HDRLEN;
                const int size = static_cast<int>(header->nlmsg_len) - NLMSG_HDRLEN - GENL_HDRLEN;
                if (size > 0)
                    visit(payload, size);
                if (!(header->nlmsg_flags & NLM_F_MULTI))
                    return true;
            }
        }
        return false;
    }

  private:
    int fd_ = -1;
    uint32_t sequence_ = 0;
    std::vector<char> message_;
};

// Calls found(type, data, size) for each attribute of a block.
template <typename Found>
void Attributes(const char* data, int size, Found found)
{
    while (size >= static_cast<int>(NLA_HDRLEN))
    {
        const auto* attribute = reinterpret_cast<const nlattr*>(data);
        const int length = attribute->nla_len;
        if (length < static_cast<int>(NLA_HDRLEN) || length > size)
            return;
        found(attribute->nla_type & NLA_TYPE_MASK, data + NLA_HDRLEN, length - static_cast<int>(NLA_HDRLEN));
        const int step = static_cast<int>(NLA_ALIGN(length));
        data += step;
        size -= step;
    }
}

inline uint16_t Nl80211Family(Socket& socket)
{
    socket.Begin(GENL_ID_CTRL, 0, CTRL_CMD_GETFAMILY);
    socket.Put(CTRL_ATTR_FAMILY_NAME, "nl80211", sizeof("nl80211"));
    uint16_t family = 0;
    if (socket.Send())
        socket.Receive([&](const char* data, int size) {
            Attributes(data, size, [&](int type, const char* value, int length) {
                if (type == CTRL_ATTR_FAMILY_ID && length >= 2)
                    std::memcpy(&family, value, 2);
            });
        });
    return family;
}

} // namespace detail

// The signal of the access point a Wi-Fi interface is connected to, in dBm;
// 0 when the kernel does not tell. As "iw dev <name> link": the associated
// access point from the scan results, then its station's signal (some
// drivers, such as the H700 handhelds', list no station without its address).
inline int SignalDbm(uint32_t ifindex)
{
    detail::Socket socket;
    if (!socket.ok())
        return 0;
    static uint16_t family = 0;
    if (family == 0)
        family = detail::Nl80211Family(socket);
    if (family == 0)
        return 0;

    unsigned char access_point[6] {};
    bool associated = false;
    int scan_mbm = 0;
    socket.Begin(family, NLM_F_DUMP, NL80211_CMD_GET_SCAN);
    socket.Put(NL80211_ATTR_IFINDEX, &ifindex, sizeof(ifindex));
    if (!socket.Send())
        return 0;
    socket.Receive([&](const char* data, int size) {
        detail::Attributes(data, size, [&](int type, const char* value, int length) {
            if (type != NL80211_ATTR_BSS || associated)
                return;
            unsigned char address[6] {};
            int32_t mbm = 0;
            bool has_status = false;
            detail::Attributes(value, length, [&](int field, const char* data, int field_length) {
                if (field == NL80211_BSS_BSSID && field_length >= 6)
                    std::memcpy(address, data, 6);
                else if (field == NL80211_BSS_SIGNAL_MBM && field_length >= 4)
                    std::memcpy(&mbm, data, 4);
                else if (field == NL80211_BSS_STATUS)
                    has_status = true;
            });
            if (has_status)
            {
                std::memcpy(access_point, address, 6);
                scan_mbm = mbm;
                associated = true;
            }
        });
    });
    if (!associated)
        return 0;

    int signal = 0;
    socket.Begin(family, 0, NL80211_CMD_GET_STATION);
    socket.Put(NL80211_ATTR_IFINDEX, &ifindex, sizeof(ifindex));
    socket.Put(NL80211_ATTR_MAC, access_point, sizeof(access_point));
    if (socket.Send())
        socket.Receive([&](const char* data, int size) {
            detail::Attributes(data, size, [&](int type, const char* value, int length) {
                if (type != NL80211_ATTR_STA_INFO)
                    return;
                detail::Attributes(value, length, [&](int info, const char* field, int field_length) {
                    if (info == NL80211_STA_INFO_SIGNAL && field_length >= 1)
                        signal = static_cast<int8_t>(field[0]);
                });
            });
        });
    // The scan's figure (in 1/100 dBm) when the station has none.
    return signal != 0 ? signal : scan_mbm / 100;
}

// The first Wi-Fi interface that is up (a "wireless" folder in sysfs), with
// its signal.
inline Link ReadLink()
{
    Link link;
    DIR* folder = opendir("/sys/class/net");
    if (!folder)
        return link;
    while (dirent* entry = readdir(folder))
    {
        const std::string name = entry->d_name;
        if (name.empty() || name[0] == '.')
            continue;
        const std::string base = "/sys/class/net/" + name;
        if (access((base + "/wireless").c_str(), F_OK) != 0 || detail::FirstLine(base + "/operstate") != "up")
            continue;
        link.name = name;
        const unsigned long index = std::strtoul(detail::FirstLine(base + "/ifindex").c_str(), nullptr, 10);
        if (index > 0)
            link.signal_dbm = SignalDbm(static_cast<uint32_t>(index));
        break;
    }
    closedir(folder);
    return link;
}

// A cable (or USB adapter) that is plugged in: a real device, not wireless,
// with a carrier.
inline bool EthernetConnected()
{
    bool found = false;
    DIR* folder = opendir("/sys/class/net");
    if (!folder)
        return false;
    while (dirent* entry = readdir(folder))
    {
        const std::string name = entry->d_name;
        if (name.empty() || name[0] == '.')
            continue;
        const std::string base = "/sys/class/net/" + name;
        if (access((base + "/device").c_str(), F_OK) != 0 || access((base + "/wireless").c_str(), F_OK) == 0)
            continue;
        if (detail::FirstLine(base + "/carrier") == "1")
        {
            found = true;
            break;
        }
    }
    closedir(folder);
    return found;
}

// Bars from 0 to 3, as phones show them.
inline int Bars(int signal_dbm)
{
    if (signal_dbm >= -60)
        return 3;
    if (signal_dbm >= -70)
        return 2;
    if (signal_dbm >= -80)
        return 1;
    return 0;
}

} // namespace nxnow::linux_wifi

#ifndef DITPRO_KERNEL_KPM_KO_H
#define DITPRO_KERNEL_KPM_KO_H

#include <dirent.h>
#include <fcntl.h>
#include <initializer_list>
#include <memory>
#include <optional>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <string_view>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <utility>
#include <vector>

enum MEMTYPR {
    MEMINIT = 1UL << 1,
    MEMREAD = 1UL << 2,
    MEMWRITE = 1UL << 3,
    MEMCPU = 1UL << 4,
    MEMPROTNC = 1UL << 5,
    MEMREADLIST = 1UL << 6,
    MEMREADARRAY = 1UL << 7,
    MEMUNINSTALL = 1UL << 9,
};

enum OTHERTYPR {
    PROCESSPID = 1UL << 10,
    MODULEBASE = 1UL << 11,
    HIDEPID = 1UL << 12,
    UNHIDEPID = 1UL << 13,
    HIDEEVENT = 1UL << 14,
    UNHIDEEVENT = 1UL << 15,
    GETUSERMAPS = 1UL << 22,
    LINGYE = 1UL << 25,
};

#define __NR_syscall_ 18
#define __FLAGS 1UL << 0
#define __CHECKSUCCESS (1UL << 30)

enum {
    DRIVERSUCCESS = 616,
};

struct Ditpro_uct_base {
    pid_t pid;
    const char *name;
    uint64_t base;
    uint64_t end;
};

struct Ditpro_uct_kpm {
    uint64_t addr;
    void *buffer;
    uint64_t size;
} __attribute__((aligned(8)));

struct Ditpro_uct_kpm_list {
    uint64_t addr[10];
    void *buffer;
    uint64_t size;
} __attribute__((aligned(8)));

struct Ditpro_uct_array {
    uint64_t count;
    uint64_t array_addr;
    void *buffer;
    uint64_t size;
} __attribute__((aligned(8)));

struct Ditpro_user_maps {
    unsigned int pid;
    unsigned long count;
    char *lists;
};

struct Dit_Device_Uct {
    char name[32];
    unsigned long addr;
};

class DitProDriver
{
private:
    pid_t pid = -1;
    int fd = -1;

    bool is_kpm() const
    {
        return DriverInput == 0;
    }

    bool is_ko() const
    {
        return DriverInput == 1;
    }

public:
    uint32_t *mode = nullptr;
    bool *cpuaddr = nullptr;
    int DriverInput = 0;

    void start_drivers(int selection = -1)
    {
        if (selection == 0 || selection == 1)
        {
            DriverInput = selection;
        }

        fd = -1;

        if (is_ko())
        {
            int check = __CHECKSUCCESS;
            if (syscall(__NR_syscall_, &check) != DRIVERSUCCESS)
            {
                printf("未刷入驱动程序或者不成功");
                exit(1);
            }

            int flags = DRIVERSUCCESS;
            fd = syscall(__NR_syscall_, &flags);
            if (fd < 0)
            {
                printf("未刷入驱动程序或者不成功");
                exit(1);
            }
            printf("ditpro_ko 驱动\n");
            return;
        }

        long check = syscall(__NR_syscall_, (__FLAGS | __CHECKSUCCESS));
        if (check != DRIVERSUCCESS)
        {
            printf("未刷入驱动程序或者不成功");
            exit(1);
        }
        printf("ditpro_kpm 驱动\n");
    }

    bool init_pid(pid_t target_pid)
    {
        pid = target_pid;
        if (pid <= 0)
        {
            return false;
        }

        if (is_kpm())
        {
            return syscall(__NR_syscall_, (__FLAGS | MEMINIT), pid) == 0;
        }
        if (is_ko() && fd >= 0)
        {
            return ioctl(fd, (__FLAGS | MEMINIT), pid) > 0;
        }
        return false;
    }

    bool read(uintptr_t addr, void *buffer, size_t size) const
    {
        if (pid <= 0 || buffer == nullptr || size == 0)
        {
            return false;
        }

        addr &= 0xFFFFFFFFFFFFULL;

        if (is_kpm())
        {
            uint64_t flags = (__FLAGS | MEMREAD);
            if (cpuaddr != nullptr && *cpuaddr)
            {
                flags |= MEMCPU;
            }
            if (mode != nullptr && static_cast<int>(*mode) != 0)
            {
                flags |= MEMPROTNC;
            }

            Ditpro_uct_kpm ptr{addr, buffer, size};
            return syscall(__NR_syscall_, flags, &ptr) == 0;
        }

        if (is_ko() && fd >= 0)
        {
            Ditpro_uct_kpm ptr{addr, buffer, static_cast<uint64_t>(size)};
            return ioctl(fd, (__FLAGS | MEMREAD), &ptr) == 0;
        }

        return false;
    }

    bool write(uintptr_t addr, void *buffer, size_t size) const
    {
        if (pid <= 0 || buffer == nullptr || size == 0)
        {
            return false;
        }

        addr &= 0xFFFFFFFFFFFFULL;

        if (is_kpm())
        {
            uint64_t flags = (__FLAGS | MEMWRITE);
            if (cpuaddr != nullptr && *cpuaddr)
            {
                flags |= MEMCPU;
            }
            if (mode != nullptr && static_cast<int>(*mode) != 0)
            {
                flags |= MEMPROTNC;
            }

            Ditpro_uct_kpm ptr{addr, buffer, size};
            return syscall(__NR_syscall_, flags, &ptr) == 0;
        }

        if (is_ko() && fd >= 0)
        {
            Ditpro_uct_kpm ptr{addr, buffer, static_cast<uint64_t>(size)};
            return ioctl(fd, (__FLAGS | MEMWRITE), &ptr) == 0;
        }

        return false;
    }

    template <typename T>
    bool write(uintptr_t addr, T value) const
    {
        return write(addr, &value, sizeof(T));
    }

    template <typename T>
    T read(uintptr_t addr) const
    {
        alignas(8) T res{};
        if (read(addr, &res, sizeof(T)))
        {
            return res;
        }
        return {};
    }

    ~DitProDriver()
    {
        mem_uninstall();
        if (fd >= 0)
        {
            close(fd);
            fd = -1;
        }
    }

    signed int getPid(const char *name) const
    {
        if (name == nullptr)
        {
            return -1;
        }

        if (is_kpm())
        {
            return syscall(__NR_syscall_, (__FLAGS | PROCESSPID), name);
        }
        if (is_ko() && fd >= 0)
        {
            return ioctl(fd, (__FLAGS | PROCESSPID), name);
        }
        return -1;
    }

    signed long getBase(pid_t target_pid, char *name) const
    {
        if (name == nullptr)
        {
            return 0;
        }

        Ditpro_uct_base ptr{target_pid, name, 0, 0};
        if (is_kpm())
        {
            if (syscall(__NR_syscall_, (__FLAGS | MODULEBASE), &ptr) == 0)
            {
                return ptr.base;
            }
            return 0;
        }
        if (is_ko() && fd >= 0)
        {
            if (ioctl(fd, (__FLAGS | MODULEBASE), &ptr) == 0)
            {
                return ptr.base;
            }
        }
        return 0;
    }

    unsigned long read_list(std::initializer_list<unsigned long> nums, void *buffer, unsigned long size) const
    {
        if (!is_kpm() || buffer == nullptr || size == 0)
        {
            return size;
        }

        Ditpro_uct_kpm_list ptr{};
        memset(ptr.addr, 0xFF, sizeof(ptr.addr));

        size_t i = 0;
        for (unsigned long value : nums)
        {
            if (i >= 10)
            {
                return size;
            }
            ptr.addr[i++] = value;
        }

        ptr.buffer = buffer;
        ptr.size = size;

        uint64_t flags = (__FLAGS | MEMREAD | MEMREADLIST);
        return syscall(__NR_syscall_, flags, &ptr);
    }

    long read_array(unsigned long count, unsigned long addr, void *buffer, unsigned long size) const
    {
        if (!is_kpm() || buffer == nullptr || size == 0)
        {
            return size;
        }

        Ditpro_uct_array ptr{count, addr, buffer, size};
        uint64_t flags = (__FLAGS | MEMREAD | MEMREADARRAY);
        return syscall(__NR_syscall_, flags, &ptr);
    }

    std::optional<std::pair<unsigned long, unsigned long>> getBaseRange(pid_t target_pid, const char *name, bool bss = false) const
    {
        if (name == nullptr)
        {
            return std::nullopt;
        }

        Ditpro_uct_base ptr{target_pid, name, static_cast<uint64_t>(bss), static_cast<uint64_t>(bss)};
        if (is_kpm())
        {
            if (syscall(__NR_syscall_, (__FLAGS | MODULEBASE), &ptr) == 0)
            {
                return std::pair<unsigned long, unsigned long>{ptr.base, ptr.end};
            }
            return std::nullopt;
        }
        if (is_ko() && fd >= 0)
        {
            if (ioctl(fd, (__FLAGS | MODULEBASE), &ptr) == 0)
            {
                return std::pair<unsigned long, unsigned long>{ptr.base, ptr.end};
            }
        }
        return std::nullopt;
    }

    std::optional<std::vector<std::string>> getMaps(pid_t target_pid) const
    {
        std::vector<std::string> vec;
        constexpr int max_lines = 10000;
        constexpr int line_size = 512;
        Ditpro_user_maps maps{};
        maps.pid = target_pid;
        maps.count = max_lines;
        maps.lists = static_cast<char *>(malloc(max_lines * line_size));
        if (!maps.lists)
        {
            return std::nullopt;
        }

        memset(maps.lists, 0, max_lines * line_size);
        long count = is_kpm()
            ? syscall(__NR_syscall_, (__FLAGS | GETUSERMAPS), &maps)
            : ((is_ko() && fd >= 0) ? ioctl(fd, (__FLAGS | GETUSERMAPS), &maps) : -1);
        if (count > 2)
        {
            for (int i = 0; i < count; ++i)
            {
                vec.emplace_back(maps.lists + i * line_size);
            }
            free(maps.lists);
            return vec;
        }

        free(maps.lists);
        return std::nullopt;
    }

    void mem_uninstall() const
    {
        if (is_kpm())
        {
            syscall(__NR_syscall_, (__FLAGS | MEMUNINSTALL));
        }
        else if (is_ko() && fd >= 0)
        {
            ioctl(fd, (__FLAGS | MEMUNINSTALL));
        }
    }

    int hideproc() const
    {
        if (is_kpm())
        {
            return syscall(__NR_syscall_, (__FLAGS | HIDEPID), gettid());
        }
        if (is_ko() && fd >= 0)
        {
            return ioctl(fd, (__FLAGS | HIDEPID), gettid());
        }
        return -1;
    }

    void unhideproc() const
    {
        if (is_kpm())
        {
            syscall(__NR_syscall_, (__FLAGS | UNHIDEPID), gettid());
        }
        else if (is_ko() && fd >= 0)
        {
            ioctl(fd, (__FLAGS | UNHIDEPID), gettid());
        }
    }

    static int setts(int value)
    {
        FILE *file = fopen("/proc/sys/kernel/kptr_restrict", "r+");
        if (!file)
        {
            printf("Failed to open /proc/sys/kernel/kptr_restrict\n");
            return -2;
        }

        char buf[2];
        snprintf(buf, sizeof(buf), "%d", value);
        fwrite(buf, strlen(buf), 1, file);
        fclose(file);
        return 0;
    }

    unsigned long get_symbol_from_proc(const char *name) const
    {
        if (setts(0))
        {
            return 0;
        }

        FILE *fp = fopen("/proc/kallsyms", "r");
        if (!fp)
        {
            printf("kallsyms open frined\n");
            return 0;
        }

        char buf[256];
        unsigned long addr = 0;
        while (fgets(buf, sizeof(buf), fp))
        {
            char sym_name[128] = {0};
            char type = 0;
            if (sscanf(buf, "%lx %c %127s", &addr, &type, sym_name) == 3)
            {
                if (strcmp(sym_name, name) == 0)
                {
                    break;
                }
            }
            addr = 0;
        }

        fclose(fp);
        setts(2);
        return addr;
    }

    int hideevent(const char *name) const
    {
        if (name == nullptr)
        {
            return 1;
        }

        if (is_kpm())
        {
            return syscall(__NR_syscall_, (__FLAGS | HIDEEVENT), name);
        }
        if (is_ko() && fd >= 0)
        {
            Dit_Device_Uct ptr{};
            ptr.addr = get_symbol_from_proc("input_dev_list");
            if (!ptr.addr)
            {
                return 1;
            }
            strncpy(ptr.name, name, sizeof(ptr.name) - 1);
            return ioctl(fd, (__FLAGS | HIDEEVENT), &ptr);
        }
        return 1;
    }

    int unhideevent() const
    {
        if (is_kpm())
        {
            return syscall(__NR_syscall_, (__FLAGS | UNHIDEEVENT));
        }
        if (is_ko() && fd >= 0)
        {
            return ioctl(fd, (__FLAGS | UNHIDEEVENT));
        }
        return 1;
    }
};

using DitProKpmDriver = DitProDriver;

inline std::unique_ptr<DitProDriver> ditpro_kpm_driver;

#endif

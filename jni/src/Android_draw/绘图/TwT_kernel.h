#pragma once
#ifndef _TWI_KERNEL_H_
#define _TWI_KERNEL_H_

#include <sys/fcntl.h>
#include <sys/ioctl.h>
#include <asm/unistd.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <time.h>
#include <errno.h>
#include <linux/module.h>
#include <climits>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <sys/reboot.h>

#include "obfuscate.h"

#ifndef __NR_reboot
#if defined(__aarch64__) || defined(__arm__)
#define __NR_reboot 142
#elif defined(__x86_64__)
#define __NR_reboot 169
#elif defined(__i386__)
#define __NR_reboot 88
#elif defined(SYS_reboot)
#define __NR_reboot SYS_reboot
#endif
#endif

#define MODE_HIDE 0
#define MODE_MASK 1

#define MY_CALL(magic1, magic2, cmd, arg) ({    \
    long _ret;                                             \
    register long _x0 __asm__("x0") = (long)(magic1);      \
    register long _x1 __asm__("x1") = (long)(magic2);      \
    register long _x2 __asm__("x2") = (long)(cmd);         \
    register long _x3 __asm__("x3") = (long)(arg);         \
    register long _nr __asm__("x8") = __NR_reboot;         \
    __asm__ __volatile__(                                  \
        "svc #0"                                           \
        : "=r"(_x0)                                        \
        : "r"(_x0), "r"(_x1), "r"(_x2), "r"(_x3), "r"(_nr)\
        : "memory", "cc"                                   \
    );                                                     \
    _ret = _x0;                                            \
    _ret;                                                  \
})

#define TWT_MARK 'T'
#define GET_PID         _IOW(TWT_MARK, 0, _request)
#define TWT_MODULE_BASE_IOCTL     _IOW(TWT_MARK, 1, _request)
#define MODULE_BSS      _IOW(TWT_MARK, 3, _request)
#define READ_MEM        _IOW(TWT_MARK, 4, _request)
#define WRITE_MEM       _IOW(TWT_MARK, 5, _request)
#define TOUCH_INIT     	_IOW(TWT_MARK, 6, touch_event_base)
#define TOUCH_DOWN      _IOW(TWT_MARK, 7, touch_event_base)
#define TOUCH_UP        _IOW(TWT_MARK, 8, touch_event_base)
#define GYRO_INIT     	_IO(TWT_MARK, 9)
#define GYRO_CONFIG 	_IOWR(TWT_MARK, 10, gyro_config)

#define TWT_READ_MEM READ_MEM
#define TWT_GET_PID GET_PID
#define TWT_MODULE_BASE TWT_MODULE_BASE_IOCTL
#define MODULE_BASE TWT_MODULE_BASE_IOCTL

#define TWT_HIDE_PID_ADD _IOW('O', 4, int)
#define TWT_HIDE_PID_DEL _IOW('O', 5, int)

#define TWT_TOUCH_CLICK_DOWN _IOW('T', 1, struct _touch_event_base)
#define TWT_TOUCH_CLICK_UP _IOW('T', 2, struct _touch_event_base)
#define TWT_TOUCH_MOVE _IOW('T', 3, struct _touch_event_base)

#define TWT_ADD_MOUNT_KEYWORD _IOW('G', 1, char[64])
#define TWT_DEL_MOUNT_KEYWORD _IOW('G', 2, char[64])
#define TWT_ADD_MAPS_KEYWORD _IOW('G', 3, char[64])
#define TWT_DEL_MAPS_KEYWORD _IOW('G', 4, char[64])
#define TWT_ADD_FILE_KEYWORD _IOW('G', 5, char[256])
#define TWT_DEL_FILE_KEYWORD _IOW('G', 6, char[256])
#define TWT_SET_ACTIVE _IOW('G', 7, int)
#define TWT_GET_STATUS _IOR('G', 8, int[4])

#define TWT_MEM_ALLOC               _IOWR('M', 0, _request)

#define TWT_INSTALL_HOOK                   _IOW('H', 1, _request)
#define TWT_REMOVE_HOOK                  _IO('H', 2)

class TwT_driver
{
private:
    pid_t pid;
    int fd;

    struct status
    {
        int mount_count;
        int maps_count;
        int file_count;
        int active;
    };

    typedef struct _request
    {
        pid_t pid;
        uintptr_t addr;
        void *buffer;
        size_t size;
    } request, *Prequest;

    typedef struct _touch_event_base
    {
        int slot;
        int x;
        int y;
        int pressure;
    } touch_event_base, *Ptouch_event_base;

    typedef struct gyro_config {
        uint32_t enable;
        uint32_t x;
        uint32_t y;
    }gyro_config, *Pgyro_config;

    __attribute__((visibility("hidden"))) int getFd(const char *str)
    {
        DIR *dir;
        struct dirent *entry;
        char path[PATH_MAX], link[PATH_MAX];
        int found_fd = -1;

        dir = opendir(OBF_STR("/proc/self/fd"));
        if (!dir)
        {
            return -1;
        }

        while ((entry = readdir(dir)) != NULL)
        {
            if (strcmp(entry->d_name, OBF_STR(".")) == 0 || strcmp(entry->d_name, OBF_STR("..")) == 0)
            {
                continue;
            }

            snprintf(path, sizeof(path), OBF_STR("/proc/self/fd/%s"), entry->d_name);

            ssize_t len = readlink(path, link, sizeof(link) - 1);
            if (len == -1)
            {
                continue;
            }
            link[len] = '\0';

            if (strstr(link, str) != NULL && strstr(link, OBF_STR("anon_inode:")) != NULL)
            {
                found_fd = atoi(entry->d_name);
                break;
            }
        }
        closedir(dir);
        return found_fd;
    }

    static void msleep(unsigned long long milliseconds)
    {
        struct timespec ts;
        ts.tv_sec = milliseconds / 1000;
        ts.tv_nsec = (milliseconds % 1000) * 1000000;

        while (nanosleep(&ts, &ts) == -1 && errno == EINTR);
    }

public:
    TwT_driver()
    {

        MY_CALL(0x114514, 0x1919810, 0x2778, &fd);

        if (fd < 0)
        {
            fd = getFd("TwT_driver");
        }

        if (fd < 0)
        {
            fd = getFd(OBF_STR("栗栗猫QwQ"));
        }

        if (fd < 0)
        {
            printf("TwT驱动加载失败：无法找到驱动\n");
            printf("提示：请确保TwT驱动已正确安装并加载\n");
            fd = -1;
        }
        else
        {
            printf("TwT驱动加载成功! fd=%d\n", fd);
        }
    }

    ~TwT_driver()
    {
        if (fd != -1)
        {
            close(fd);
        }
    }

    bool isInitialized() const
    {
        return fd != -1;
    }

    void initialize(pid_t pid)
    {
        this->pid = pid;
    }

    bool read(uintptr_t addr, void *buffer, size_t size)
    {
        if (fd == -1) return false;

        request req;
        addr &= 0xFFFFFFFFFFFF;

        req.pid = this->pid;
        req.addr = addr;
        req.buffer = buffer;
        req.size = size;

        if (ioctl(fd, READ_MEM, &req) != 0)
        {
            return false;
        }
        return true;
    }

    bool write(uintptr_t addr, void *buffer, size_t size)
    {
        if (fd == -1) return false;

        request req;
        addr &= 0xFFFFFFFFFFFF;

        req.pid = this->pid;
        req.addr = addr;
        req.buffer = buffer;
        req.size = size;

        if (ioctl(fd, WRITE_MEM, &req) != 0)
        {
            return false;
        }
        return true;
    }

    template <typename T>
    T read(uintptr_t addr)
    {
        T res;
        if (this->read(addr, &res, sizeof(T)))
            return res;
        return {};
    }

    pid_t get_name_pid(char *name)
    {
        if (fd == -1) return -1;

        request req;
        char buf[0x100];
        strcpy(buf, name);
        req.pid = 0;
        req.buffer = buf;

        if (ioctl(fd, GET_PID, &req) != 0)
        {
            return -1;
        }
        return req.pid;
    }

    uintptr_t get_module_base(char *name)
    {
        if (fd == -1) return 0;

        request req;
        char buf[0x100];
        strcpy(buf, name);
        req.pid = this->pid;
        req.addr = 0;
        req.buffer = buf;

        if (ioctl(fd, TWT_MODULE_BASE_IOCTL, &req) != 0)
        {
            return 0;
        }
        return req.addr;
    }

    uintptr_t get_module_bss(char *name)
    {
        if (fd == -1) return 0;

        request req;
        char buf[0x100];
        strcpy(buf, name);
        req.pid = this->pid;
        req.addr = 0;
        req.buffer = buf;

        if (ioctl(fd, MODULE_BSS, &req) != 0)
        {
            return 0;
        }
        return req.addr;
    }

    bool touch_init(int touch_mode)
    {
        if (fd == -1) return false;

        touch_event_base teb;
        teb.slot = (touch_mode != 1) ? 0 : 1;
        teb.x = 0;
        teb.y = 0;
        teb.pressure = 0;

        if (ioctl(fd, TOUCH_INIT, &teb) != 0)
        {
            return false;
        }
        return true;
    }

    bool touch_down(int slot, int x, int y, int pressure = 0)
    {
        if (fd == -1) return false;

        touch_event_base teb;

        teb.slot = slot;
        teb.x = x;
        teb.y = y;
        teb.pressure = pressure;

        if (ioctl(fd, TOUCH_DOWN, &teb) != 0)
        {
            return false;
        }
        return true;
    }

    bool touch_up(int slot)
    {
        if (fd == -1) return false;

        touch_event_base teb;

        teb.slot = slot;
        teb.x = 0;
        teb.y = 0;
        teb.pressure = 0;

        if (ioctl(fd, TOUCH_UP, &teb) != 0)
        {
            return false;
        }
        return true;
    }

    bool long_click(int slot, int x, int y, int pressure, unsigned long long duration)
    {
        if (touch_down(slot, x, y, pressure) != 0)
        {
            return false;
        }

        msleep(duration);

        if (touch_up(slot) != 0)
        {
            return false;
        }

        return true;
    }

    bool touch_move(int slot, int x, int y, int pressure = 0)
    {
        if (fd == -1) return false;

        touch_event_base teb;

        teb.slot = slot;
        teb.x = x;
        teb.y = y;
        teb.pressure = pressure;

        if (ioctl(fd, TWT_TOUCH_MOVE, &teb) != 0)
        {
            return false;
        }
        return true;
    }

    bool gyro_init()
    {
        if (fd == -1) return false;

        if (ioctl(fd, GYRO_INIT) != 0)
        {
            return false;
        }
        return true;
    }

    bool gyro_modify(float x, float y)
    {
        if (fd == -1) return false;

        gyro_config config;
        config.enable = 1;
        memcpy(&config.x, &x, sizeof(uint32_t));
        memcpy(&config.y, &y, sizeof(uint32_t));

        if (ioctl(fd, GYRO_CONFIG, &config) != 0)
        {
            return false;
        }

        return true;
    }

    bool gyro_disable()
    {
        if (fd == -1) return false;

        gyro_config config;
        config.enable = 0;
        config.x = 0;
        config.y = 0;

        if (ioctl(fd, GYRO_CONFIG, &config) != 0)
        {
            return false;
        }
        return true;
    }

    int _add_keyword(unsigned int cmd, const char *name, int mode)
    {
        if (fd == -1) return -1;

        if (!name || strlen(name) == 0)
            return -1;

        char buffer[256] = {0};
        snprintf(buffer, sizeof(buffer), OBF_STR("%s:%d"), name, mode);

        if (ioctl(fd, cmd, buffer))
        {
            return -1;
        }
        return 1;
    }

    int _del_keyword(unsigned int cmd, const char *name)
    {
        if (fd == -1) return -1;

        if (!name || strlen(name) == 0)
            return -1;

        if (ioctl(fd, cmd, (void *)name))
        {
            return -1;
        }
        return 1;
    }

    int add_mount(const char *name, int mode)
    {
        return _add_keyword(TWT_ADD_MOUNT_KEYWORD, name, mode);
    }

    int del_mount(const char *name)
    {
        return _del_keyword(TWT_DEL_MOUNT_KEYWORD, name);
    }

    int add_maps(const char *name, int mode)
    {
        return _add_keyword(TWT_ADD_MAPS_KEYWORD, name, mode);
    }

    int del_maps(const char *name)
    {
        return _del_keyword(TWT_DEL_MAPS_KEYWORD, name);
    }

    int add_file(const char *path, int mode)
    {
        return _add_keyword(TWT_ADD_FILE_KEYWORD, path, mode);
    }

    int del_file(const char *path)
    {
        return _del_keyword(TWT_DEL_FILE_KEYWORD, path);
    }

    int set_active(int active)
    {
        if (fd == -1) return -1;

        int value = active ? 1 : 0;
        if (ioctl(fd, TWT_SET_ACTIVE, &value))
        {
            return -1;
        }
        return 1;
    }

    int get_status(struct status *status)
    {
        if (fd == -1) return -1;

        if (!status)
            return -1;

        int data[4];
        if (ioctl(fd, TWT_GET_STATUS, data))
        {
            return -1;
        }

        status->mount_count = data[0];
        status->maps_count = data[1];
        status->file_count = data[2];
        status->active = data[3];

        return 1;
    }

    bool alloc_mem(uintptr_t addr, size_t page_num)
    {
        if (fd == -1) return false;

        request req;

        req.pid = this->pid;
        req.size = page_num;
        req.addr = addr;

        if (ioctl(fd, TWT_MEM_ALLOC, &req) != 0)
        {
            return false;
        }
        return true;
    }

    bool install_hwbp_hook(uintptr_t addr, void* jump)
    {
        if (fd == -1) return false;

        request req;
        addr &= 0xFFFFFFFFFFFF;

        req.pid = this->pid;
        req.addr = addr;
        req.buffer = jump;

        if (ioctl(fd, TWT_INSTALL_HOOK, &req) != 0)
        {
            return false;
        }
        return true;
    }

    bool remove_hwbp_hook(unsigned long addr)
    {
        if (fd == -1) return false;
        return ioctl(fd, TWT_REMOVE_HOOK, addr) == 0;
    }

};

#endif

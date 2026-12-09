#ifndef PARADISE_DRIVER_USER_H
#define PARADISE_DRIVER_USER_H

#include <stdint.h>
#include <sys/types.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <dirent.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <mutex>

#ifndef __NR_reboot
#  if defined(__aarch64__) || defined(__arm__)
#    define __NR_reboot 142
#  elif defined(__x86_64__)
#    define __NR_reboot 169
#  elif defined(__i386__)
#    define __NR_reboot 88
#  elif defined(SYS_reboot)
#    define __NR_reboot SYS_reboot
#  else
#    error "__NR_reboot not defined and cannot be determined for this architecture"
#  endif
#endif

#define PARADISE_INSTALL_MAGIC1  0xB066594D
#define PARADISE_INSTALL_MAGIC2  0xB3664A52
#define PARADISE_DRIVER_NAME     "[eventpoll]"

#define PARADISE_GYRO_MASK_GYRO  (1u << 0)
#define PARADISE_GYRO_MASK_UNCAL (1u << 1)
#define PARADISE_GYRO_MASK_ALL   (PARADISE_GYRO_MASK_GYRO | PARADISE_GYRO_MASK_UNCAL)

struct paradise_memory_rw_cmd {
    pid_t      pid;
    uintptr_t  src_va;
    uintptr_t  dst_va;
    size_t     size;
    uintptr_t  phy_addr;
};

struct paradise_get_module_base_cmd {
    pid_t      pid;
    char       name[256];
    uintptr_t  base;
    uintptr_t  end;
    int        vm_flag;
};

struct paradise_find_proc_cmd {
    pid_t  pid;
    char   name[256];
};

struct paradise_is_proc_alive_cmd {
    pid_t  pid;
    int    alive;
};

struct paradise_hide_proc_cmd {
    pid_t  pid;
    int    hide;
};

#define PARADISE_HIDE_PATH_MAX 512
struct paradise_hide_path_cmd {
    char  path[PARADISE_HIDE_PATH_MAX];
    int   hide;
};

struct paradise_list_processes_cmd {
    uint8_t *bitmap;
    size_t   bitmap_size;
    size_t   process_count;
};

struct paradise_gyro_config_cmd {
    int       enable;
    uint32_t  type_mask;
    float     x;
    float     y;
};

#define PARADISE_TOUCH_DOWN  0
#define PARADISE_TOUCH_MOVE  1
#define PARADISE_TOUCH_UP    2

struct paradise_touch_init_cmd {
    int  max_x;
    int  max_y;
};

struct paradise_touch_event_cmd {
    int  action;
    int  slot;
    int  x;
    int  y;
};

struct paradise_remap_va_rx_cmd {
    pid_t      pid;
    uintptr_t  va;
    uintptr_t  phys_addr;
};

struct paradise_pin_va_cmd {
    pid_t      pid;
    uintptr_t  va;
};

#define PARADISE_IOCTL_READ_MEMORY            _IOWR('W',  9, struct paradise_memory_rw_cmd)
#define PARADISE_IOCTL_GET_MODULE_BASE        _IOWR('W', 10, struct paradise_get_module_base_cmd)
#define PARADISE_IOCTL_FIND_PROCESS           _IOWR('W', 11, struct paradise_find_proc_cmd)
#define PARADISE_IOCTL_WRITE_MEMORY           _IOWR('W', 12, struct paradise_memory_rw_cmd)
#define PARADISE_IOCTL_IS_PROCESS_ALIVE       _IOWR('W', 13, struct paradise_is_proc_alive_cmd)
#define PARADISE_IOCTL_HIDE_PROCESS           _IOWR('W', 14, struct paradise_hide_proc_cmd)
#define PARADISE_IOCTL_LIST_PROCESSES         _IOWR('W', 19, struct paradise_list_processes_cmd)
#define PARADISE_IOCTL_GYRO_CONFIG            _IOWR('W', 21, struct paradise_gyro_config_cmd)
#define PARADISE_IOCTL_HIDE_PATH              _IOWR('W', 22, struct paradise_hide_path_cmd)
#define PARADISE_IOCTL_TOUCH_INIT             _IOR ('W', 30, struct paradise_touch_init_cmd)
#define PARADISE_IOCTL_TOUCH_EVENT            _IOW ('W', 31, struct paradise_touch_event_cmd)
#define PARADISE_IOCTL_TOUCH_DESTROY          _IO  ('W', 32)
#define PARADISE_IOCTL_REMAP_VA_RX            _IOWR('W', 25, struct paradise_remap_va_rx_cmd)
#define PARADISE_IOCTL_PIN_USER_PAGE          _IOW ('W', 26, struct paradise_pin_va_cmd)

static inline uintptr_t paradise_strip_tbi(uintptr_t addr) {
    return addr & 0x00FFFFFFFFFFFFFFULL;
}

class Paradise_hook_driver {
private:
    pid_t pid;
    int   fd;

    std::mutex driver_lock;

    int install_driver_fd() {
        int out_fd = -1;
        long ret = syscall(__NR_reboot, PARADISE_INSTALL_MAGIC1, PARADISE_INSTALL_MAGIC2, 0, &out_fd);

        if (out_fd < 0) {
            printf("install_driver_fd: fd not installed, ret=%ld, errno=%d\n", ret, errno);
            return -1;
        }

        printf("install_driver_fd: fd=%d installed successfully\n", out_fd);
        return out_fd;
    }

    void ensure_connected() {
        fd = install_driver_fd();
        if (fd < 0) {
            printf("Paradise: 无法连接驱动（未刷入或不可用），相关 API 将失败\n");
            exit(1);
        }
        printf("识别到Paradise Driver | fd %d\n", fd);
    }

public:

    Paradise_hook_driver() : pid(0), fd(-1) {
        ensure_connected();
    }

    ~Paradise_hook_driver() {
        if (fd >= 0) {
            close(fd);
            fd = -1;
        }
    }

    void initialize(pid_t target_pid) { this->pid = target_pid; }

    pid_t get_pid(const char *name) {
        if (fd < 0)
            return 0;

        struct paradise_find_proc_cmd cmd = {};
        strncpy(cmd.name, name, sizeof(cmd.name) - 1);

        if (ioctl(fd, PARADISE_IOCTL_FIND_PROCESS, &cmd) != 0)
            return 0;

        return cmd.pid;
    }

    uintptr_t get_module_base(const char *name) {
        if (fd < 0 || this->pid <= 0)
            return 0;

        struct paradise_get_module_base_cmd cmd = {this->pid, "", 0, 0, 0};
        strncpy(cmd.name, name, sizeof(cmd.name) - 1);
        if (ioctl(fd, PARADISE_IOCTL_GET_MODULE_BASE, &cmd) != 0)
            return 0;
        return cmd.base;
    }

    bool get_module_range(const char *name, uintptr_t *base_out, uintptr_t *end_out) {
        if (!name || !base_out || !end_out || fd < 0 || this->pid <= 0)
            return false;

        struct paradise_get_module_base_cmd cmd = {this->pid, "", 0, 0, 0};
        strncpy(cmd.name, name, sizeof(cmd.name) - 1);
        if (ioctl(fd, PARADISE_IOCTL_GET_MODULE_BASE, &cmd) != 0)
            return false;
        *base_out = cmd.base;
        *end_out = cmd.end;
        return true;
    }

    uintptr_t get_module_end(const char *name) {
        uintptr_t b = 0, e = 0;
        if (!get_module_range(name, &b, &e))
            return 0;
        return e;
    }

    bool gyro_update(float x, float y, uint32_t type_mask = PARADISE_GYRO_MASK_ALL, bool enable = true) {
        if (fd < 0)
            return false;

        struct paradise_gyro_config_cmd cmd{};

        cmd.enable = enable ? 1 : 0;
        cmd.type_mask = type_mask ? type_mask : PARADISE_GYRO_MASK_ALL;
        cmd.x = x;
        cmd.y = y;
        return ioctl(fd, PARADISE_IOCTL_GYRO_CONFIG, &cmd) == 0;
    }

    bool is_process_alive(pid_t check_pid, int *alive_out) {
        if (!alive_out || fd < 0)
            return false;

        struct paradise_is_proc_alive_cmd cmd = {};
        cmd.pid = check_pid;
        if (ioctl(fd, PARADISE_IOCTL_IS_PROCESS_ALIVE, &cmd) != 0)
            return false;
        *alive_out = cmd.alive;
        return true;
    }

    bool hide_process(pid_t target_pid, bool hide) {
        if (fd < 0)
            return false;

        struct paradise_hide_proc_cmd cmd = {};
        cmd.pid = target_pid;
        cmd.hide = hide ? 1 : 0;
        return ioctl(fd, PARADISE_IOCTL_HIDE_PROCESS, &cmd) == 0;
    }

    bool hide_path(const char *path, bool hide) {
        if (!path || fd < 0)
            return false;

        struct paradise_hide_path_cmd cmd = {};
        strncpy(cmd.path, path, sizeof(cmd.path) - 1);
        cmd.path[sizeof(cmd.path) - 1] = '\0';
        cmd.hide = hide ? 1 : 0;
        return ioctl(fd, PARADISE_IOCTL_HIDE_PATH, &cmd) == 0;
    }

    bool list_processes(uint8_t *bitmap, size_t bitmap_size, size_t *process_count_out) {
        if (!bitmap || bitmap_size < 8192 || fd < 0)
            return false;

        struct paradise_list_processes_cmd cmd = {};
        cmd.bitmap = bitmap;
        cmd.bitmap_size = bitmap_size;
        if (ioctl(fd, PARADISE_IOCTL_LIST_PROCESSES, &cmd) != 0)
            return false;
        if (process_count_out)
            *process_count_out = cmd.process_count;
        return true;
    }

    bool read(uintptr_t addr, void *buffer, size_t size) {
        addr = paradise_strip_tbi(addr);
        if (buffer == nullptr || this->pid <= 0 || fd < 0)
            return false;

        struct paradise_memory_rw_cmd cmd = {};
        cmd.pid = this->pid;
        cmd.src_va = addr;
        cmd.dst_va = (uintptr_t)buffer;
        cmd.size = size;

        return ioctl(fd, PARADISE_IOCTL_READ_MEMORY, &cmd) == 0;
    }

    bool write(uintptr_t addr, void *buffer, size_t size) {
        addr = paradise_strip_tbi(addr);
        if (buffer == nullptr || this->pid <= 0 || fd < 0)
            return false;

        struct paradise_memory_rw_cmd cmd = {};
        cmd.pid = this->pid;
        cmd.src_va = (uintptr_t)buffer;
        cmd.dst_va = addr;
        cmd.size = size;

        return ioctl(fd, PARADISE_IOCTL_WRITE_MEMORY, &cmd) == 0;
    }

    bool touch_init(int *max_x, int *max_y) {
        if (!max_x || !max_y || fd < 0)
            return false;

        struct paradise_touch_init_cmd cmd = {};
        if (ioctl(fd, PARADISE_IOCTL_TOUCH_INIT, &cmd) != 0)
            return false;

        *max_x = cmd.max_x;
        *max_y = cmd.max_y;
        return true;
    }

    bool touch_down(int slot, int x, int y) {
        if (fd < 0)
            return false;

        struct paradise_touch_event_cmd cmd = {};
        cmd.action = PARADISE_TOUCH_DOWN;
        cmd.slot = slot;
        cmd.x = x;
        cmd.y = y;
        return ioctl(fd, PARADISE_IOCTL_TOUCH_EVENT, &cmd) == 0;
    }

    bool touch_move(int slot, int x, int y) {
        if (fd < 0)
            return false;

        struct paradise_touch_event_cmd cmd = {};
        cmd.action = PARADISE_TOUCH_MOVE;
        cmd.slot = slot;
        cmd.x = x;
        cmd.y = y;
        return ioctl(fd, PARADISE_IOCTL_TOUCH_EVENT, &cmd) == 0;
    }

    bool touch_up(int slot) {
        if (fd < 0)
            return false;

        struct paradise_touch_event_cmd cmd = {};
        cmd.action = PARADISE_TOUCH_UP;
        cmd.slot = slot;
        cmd.x = 0;
        cmd.y = 0;
        return ioctl(fd, PARADISE_IOCTL_TOUCH_EVENT, &cmd) == 0;
    }

    bool touch_destroy() {
        if (fd < 0)
            return false;

        return ioctl(fd, PARADISE_IOCTL_TOUCH_DESTROY, 0) == 0;
    }

    bool remap_va_rx(uintptr_t va, uintptr_t *out_phys_addr) {
        va = paradise_strip_tbi(va);
        if (this->pid <= 0 || fd < 0)
            return false;
        if (va & 0xfffULL)
            return false;

        struct paradise_remap_va_rx_cmd cmd = {};
        cmd.pid = this->pid;
        cmd.va  = va;
        if (ioctl(fd, PARADISE_IOCTL_REMAP_VA_RX, &cmd) != 0)
            return false;
        if (out_phys_addr)
            *out_phys_addr = cmd.phys_addr;
        return true;
    }

    bool pin_user_page(uintptr_t va) {
        va = paradise_strip_tbi(va);
        if (this->pid <= 0 || fd < 0)
            return false;
        if (va & 0xfffULL)
            return false;

        struct paradise_pin_va_cmd cmd = {};
        cmd.pid = this->pid;
        cmd.va  = va;
        return ioctl(fd, PARADISE_IOCTL_PIN_USER_PAGE, &cmd) == 0;
    }

    template <typename T>
    T read(uintptr_t addr) {
        T res{};
        if (this->read(addr, &res, sizeof(T)))
            return res;
        return T{};
    }

    template <typename T>
    bool write(uintptr_t addr, T value) {
        return this->write(addr, &value, sizeof(T));
    }
};

#endif

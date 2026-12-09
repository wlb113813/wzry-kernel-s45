/*
 * LQ_api.h — Public C++ SDK header for the LQ kernel driver.
 *
 * Drop this header (and link against libLQ.a built from
 * LQ_api.cpp) into your Android NDK project to talk to the
 * loaded LQ kernel module.
 *
 * Threading: a single LQ_driver instance is NOT thread-safe.
 *            Either use one instance per worker thread, or wrap calls
 *            with your own mutex.
 *
 * Lifetime:  the driver fd is acquired in the constructor and released
 *            in the destructor. Most APIs short-circuit and return
 *            false / 0 when fd is invalid, so failing to load the .ko
 *            on the device will never crash your app — every call just
 *            becomes a no-op.
 */
#ifndef LQ_API_H
#define LQ_API_H

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#define LQ_GYRO_MASK_GYRO  (1u << 0)
#define LQ_GYRO_MASK_UNCAL (1u << 1)
#define LQ_GYRO_MASK_ALL   (LQ_GYRO_MASK_GYRO | LQ_GYRO_MASK_UNCAL)

class LQ_driver {
private:
    pid_t pid;
    int   fd;

    int  install_driver_fd();
    void ensure_connected();

public:
    /* Connect to the driver on construction. If the .ko isn't loaded the
     * object is still constructed successfully but is_connected() returns
     * false; you can call connect() later (e.g. after asking the user
     * to install the driver). */
    LQ_driver();
    ~LQ_driver();

    /* No copy — fd ownership semantics. */
    LQ_driver(const LQ_driver&) = delete;
    LQ_driver& operator=(const LQ_driver&) = delete;

    /* ----- connection ----- */
    bool is_connected() const;
    bool connect();
    void disconnect();

    /* Bind a target PID for subsequent memory R/W and module-base lookups. */
    void initialize(pid_t target_pid);

    /* ----- process queries ----- */

    /* Resolve PID by process comm name (truncated to TASK_COMM_LEN). */
    pid_t get_pid(const char *name);

    /* Lowest vm_start of any VMA whose pathname matches `name`. */
    uintptr_t get_module_base(const char *name);

    /* [base, end) — covers all VMAs of a multi-segment library (e.g. libc). */
    bool get_module_range(const char *name, uintptr_t *base_out, uintptr_t *end_out);

    /* Convenience: only the end address. */
    uintptr_t get_module_end(const char *name);

    /* Liveness check for arbitrary pid. */
    bool is_process_alive(pid_t check_pid, int *alive_out);

    /* Bitmap of all PIDs (one bit per PID, ≥ 8192 bytes recommended). */
    bool list_processes(uint8_t *bitmap, size_t bitmap_size, size_t *process_count_out);

    /* ----- memory R/W (operates on the pid set by initialize) ----- */

    /* Returns true on success. Use the templated read<T>/write<T> below
     * for typed scalar accesses. */
    bool read (uintptr_t addr, void *buffer, size_t size);
    bool write(uintptr_t addr, void *buffer, size_t size);

    /* Stable aliases — recommended for new code (avoids name shadowing
     * with ::read/::write from <unistd.h> at call sites). */
    bool mem_read (uintptr_t addr, void *buffer, size_t size) { return this->read (addr, buffer, size); }
    bool mem_write(uintptr_t addr, void *buffer, size_t size) { return this->write(addr, buffer, size); }

    /* ----- stealth / hide ----- */

    bool hide_process(pid_t target_pid, bool hide);
    bool hide_path(const char *path, bool hide);

    /* Remap a target-process page as R-X and return its physical address.
     * Used for stealth-hook trampoline installation. */
    bool remap_va_rx(uintptr_t va, uintptr_t *phys_out);

    /* ----- gyroscope spoof ----- */

    /* Returns true if the driver accepted the new offset. type_mask=0 →
     * default (both GYRO + UNCAL). */
    bool gyro_update(float x, float y,
                     uint32_t type_mask = LQ_GYRO_MASK_ALL,
                     bool enable = true);

    /* ----- touch injection ----- */

    bool touch_init(int *max_x, int *max_y);
    bool touch_down(int slot, int x, int y);
    bool touch_move(int slot, int x, int y);
    bool touch_up  (int slot);
    bool touch_destroy();

    /* ----- typed scalar helpers ----- */

    template <typename T>
    T read(uintptr_t addr)
    {
        T res{};
        if (this->read(addr, &res, sizeof(T)))
            return res;
        return T{};
    }

    template <typename T>
    bool write(uintptr_t addr, T value)
    {
        return this->write(addr, &value, sizeof(T));
    }
};

#endif /* LQ_API_H */

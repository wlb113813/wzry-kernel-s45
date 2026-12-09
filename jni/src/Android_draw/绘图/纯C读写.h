#ifndef NATIVESURFACE_MEMREAD_H
#define NATIVESURFACE_MEMREAD_H

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <dirent.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <sys/mman.h>
#include <sys/uio.h>
#include <malloc.h>
#include <math.h>
#include <thread>
#include <iostream>
#include <sys/stat.h>
#include <errno.h>
#include <netdb.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <iostream>
#include <locale>
#include <string>
#include <codecvt>
#include <dlfcn.h>
#include "过缺页.h"

#define PI 3.141592653589793238
typedef unsigned int ADDRESS;
typedef char PACKAGENAME;
typedef unsigned short UTF16;

pid_t 进程 = 0;
static pid_t cached_pid = 0;

#ifndef __NR_process_vm_readv
#ifdef __NR_process_vm_readv
#define USE_PROCESS_VM_READV
#else

#define __NR_process_vm_readv 310
#define __NR_process_vm_writev 311
#endif
#endif

#ifndef __NR_process_vm_writev
#define __NR_process_vm_writev 311
#endif

struct PageCacheEntry {
    unsigned long page_addr;
    bool is_trap;
    unsigned long access_time;
};

#define PAGE_CACHE_SIZE 256
#define PAGE_SIZE_MASK (~(4095UL))
#define PAGE_SIZE_VALUE 4096

static PageCacheEntry page_cache[PAGE_CACHE_SIZE];
static unsigned long cache_access_counter = 0;
static bool cache_initialized = false;

static void init_page_cache() {
    if (cache_initialized) return;
    for (int i = 0; i < PAGE_CACHE_SIZE; i++) {
        page_cache[i].page_addr = 0;
        page_cache[i].is_trap = false;
        page_cache[i].access_time = 0;
    }
    cache_initialized = true;
}

static inline unsigned long get_page_addr(unsigned long addr) {
    return addr & PAGE_SIZE_MASK;
}

static PageCacheEntry* find_cache_entry(unsigned long page_addr) {
    for (int i = 0; i < PAGE_CACHE_SIZE; i++) {
        if (page_cache[i].page_addr == page_addr) {
            return &page_cache[i];
        }
    }
    return nullptr;
}

static PageCacheEntry* get_or_create_cache_entry(unsigned long page_addr) {
    init_page_cache();

    PageCacheEntry* entry = find_cache_entry(page_addr);
    if (entry) {
        entry->access_time = ++cache_access_counter;
        return entry;
    }

    PageCacheEntry* empty_slot = nullptr;
    for (int i = 0; i < PAGE_CACHE_SIZE; i++) {
        if (page_cache[i].page_addr == 0) {
            empty_slot = &page_cache[i];
            break;
        }
    }

    if (!empty_slot) {
        unsigned long oldest_time = cache_access_counter;
        for (int i = 0; i < PAGE_CACHE_SIZE; i++) {
            if (page_cache[i].access_time < oldest_time) {
                oldest_time = page_cache[i].access_time;
                empty_slot = &page_cache[i];
            }
        }
    }

    if (empty_slot) {
        empty_slot->page_addr = page_addr;
        empty_slot->access_time = ++cache_access_counter;

    }

    return empty_slot;
}

static void clear_page_cache() {
    for (int i = 0; i < PAGE_CACHE_SIZE; i++) {
        page_cache[i].page_addr = 0;
        page_cache[i].is_trap = false;
        page_cache[i].access_time = 0;
    }
    cache_access_counter = 0;
}

static void check_and_clear_cache_if_needed() {
    if (进程 != cached_pid) {
        clear_page_cache();
        cached_pid = 进程;
    }
}

static bool isMemoryTrap_cached(unsigned long addr) {

    check_and_clear_cache_if_needed();

    if (addr < 0x10000000 || addr > 0xFFFFFFFFFF) {
        return false;
    }

    unsigned long page_addr = get_page_addr(addr);

    PageCacheEntry* entry = find_cache_entry(page_addr);
    if (entry && entry->page_addr != 0) {

        entry->access_time = ++cache_access_counter;
        return entry->is_trap;
    }

    bool result = isMemoryTrap(addr);

    entry = get_or_create_cache_entry(page_addr);
    if (entry) {
        entry->is_trap = result;
    }

    return result;
}

static bool enable_trap_check = true;
static bool enable_trap_cache = true;

static void set_trap_check_enabled(bool enabled) {
    enable_trap_check = enabled;
    if (!enabled) {
        clear_page_cache();
    }
}

static void set_trap_cache_enabled(bool enabled) {
    enable_trap_cache = enabled;
    if (!enabled) {
        clear_page_cache();
    }
}

static inline bool fast_isMemoryTrap(unsigned long addr) {

    if (!enable_trap_check) {
        return false;
    }

    if (addr < 0x10000000 || addr > 0xFFFFFFFFFF) {
        return false;
    }

    if (enable_trap_cache) {
        return isMemoryTrap_cached(addr);
    }

    return isMemoryTrap(addr);
}

bool mem_addr_virtophy(unsigned long vaddr)
{
	if (vaddr == 0 || vaddr == 0x0000000000 || vaddr == 0x000) {
		return false;
	}

	int pageSize = getpagesize();
	unsigned long v_pageIndex = vaddr / pageSize;
	unsigned long pfn_item_offset = v_pageIndex * sizeof(uint64_t);
	uint64_t item = 0;

	char filename[64];
	snprintf(filename, sizeof(filename), "/proc/%d/pagemap", 进程);

	if (进程 <= 0) {
		return false;
	}

	int fd = open(filename, O_RDONLY);
	if (fd < 0) {
		return false;
	}

	if (lseek(fd, pfn_item_offset, SEEK_SET) < 0) {
		close(fd);
		return false;
	}

	if (read(fd, &item, sizeof(uint64_t)) != sizeof(uint64_t)) {
		close(fd);
		return false;
	}

	close(fd);

	if (0 == (item & (((uint64_t) 1) << 63))) {
		return false;
	}

	return true;
}

bool pvm_read(void *address, void *buffer, size_t size)
{
	if (进程 <= 0 || size == 0 || address == NULL || buffer == NULL) {
		return false;
	}

	struct iovec local[1];
	struct iovec remote[1];
	local[0].iov_base = buffer;
	local[0].iov_len = size;
	remote[0].iov_base = address;
	remote[0].iov_len = size;

	ssize_t bytes = syscall(__NR_process_vm_readv, 进程, local, 1, remote, 1, 0);

	if (bytes < 0) {
		return false;
	}

	return bytes == (ssize_t)size;
}

bool pvm_write(void *address, void *buffer, size_t size)
{
	if (进程 <= 0 || size == 0 || address == NULL || buffer == NULL) {
		return false;
	}

	struct iovec local[1];
	struct iovec remote[1];
	local[0].iov_base = buffer;
	local[0].iov_len = size;
	remote[0].iov_base = address;
	remote[0].iov_len = size;

	int retry_count = 0;
	const int max_retries = 3;

	while (retry_count < max_retries) {
		ssize_t bytes = syscall(__NR_process_vm_writev, 进程, local, 1, remote, 1, 0);

		if (bytes == (ssize_t)size) {
			return true;
		}

		if (bytes < 0 && (errno == EAGAIN || errno == EINTR)) {
			usleep(100 * (retry_count + 1));
			retry_count++;
			continue;
		}

		if (bytes < 0) {
			return false;
		}

		if (bytes < (ssize_t)size) {

			size_t written = (size_t)bytes;
			local[0].iov_base = (char *)buffer + written;
			local[0].iov_len = size - written;
			remote[0].iov_base = (char *)address + written;
			remote[0].iov_len = size - written;
			retry_count++;
			continue;
		}

		return false;
	}

	return false;
}

bool pvm(void *address, void *buffer, size_t size, bool iswrite)
{
	if (iswrite) {
		return pvm_write(address, buffer, size);
	} else {
		return pvm_read(address, buffer, size);
	}
}

size_t pwritev(long address, void *buffer, size_t size)
{
	if (pvm_write((void *)address, buffer, size)) {
		return size;
	}
	return 0;
}

size_t preadv(long address, void *buffer, size_t size)
{
	if (pvm_read((void *)address, buffer, size)) {
		return size;
	}
	return 0;
}

int wrirteDword(long address, int value)
{
	if (pwritev(address, &value, 4) == 4) {
		return value;
	}
	return 0;
}

float wrirteFloat(long address, float value)
{
	if (pwritev(address, &value, 4) == 4) {
		return value;
	}
	return 0.0f;
}

bool vm_readv(unsigned long address, void *buffer, size_t size)
{
	if (address == 0 || buffer == NULL || size == 0) {
		return false;
	}

	if (address < 0x1000 || address > 0x7FFFFFFFFFFF) {
		return false;
	}

	if (fast_isMemoryTrap(address)) {
		return false;
	}

	if (size > 4) {
		unsigned long end_addr = address + size - 1;
		if (end_addr > 0x7FFFFFFFFFFF) {
			return false;
		}

		if (fast_isMemoryTrap(end_addr)) {
			return false;
		}
	}

	const size_t chunk_size = 4096;
	size_t remaining = size;
	unsigned char *dst = (unsigned char *)buffer;
	unsigned long current_addr = address;

	while (remaining > 0) {
		size_t to_read = (remaining > chunk_size) ? chunk_size : remaining;

		if (current_addr < 0x1000 || current_addr > 0x7FFFFFFFFFFF) {
			return false;
		}

		if (to_read >= 4 && fast_isMemoryTrap(current_addr)) {
			return false;
		}

		if (!pvm_read((void *)current_addr, dst, to_read)) {

			if (to_read > 1) {

				for (size_t i = 0; i < to_read; i++) {
					unsigned long byte_addr = current_addr + i;
					if (byte_addr < 0x1000 || byte_addr > 0x7FFFFFFFFFFF) {
						return false;
					}

					if (fast_isMemoryTrap(byte_addr)) {
						return false;
					}
					if (!pvm_read((void *)byte_addr, dst + i, 1)) {
						return false;
					}
				}
			} else {
				return false;
			}
		}

		dst += to_read;
		current_addr += to_read;
		remaining -= to_read;
	}

	return true;
}

bool vm_writev(unsigned long address, void *buffer, size_t size)
{
	if (address == 0 || buffer == NULL || size == 0) {
		return false;
	}

	if (address < 0x1000 || address > 0x7FFFFFFFFFFF) {
		return false;
	}

	bool is_trap = fast_isMemoryTrap(address);

	if (size <= 4) {

		if (is_trap) {

			if (!mem_addr_virtophy(address)) {
				return false;
			}

		} else {

			if (!mem_addr_virtophy(address)) {
				return false;
			}
		}
	} else {

		if (is_trap) {
			return false;
		}
	}

	if (size > 4) {
		unsigned long end_addr = address + size - 1;
		if (end_addr > 0x7FFFFFFFFFFF) {
			return false;
		}

		if (fast_isMemoryTrap(end_addr)) {
			return false;
		}
	}

	const size_t chunk_size = 4096;
	size_t remaining = size;
	unsigned char *src = (unsigned char *)buffer;
	unsigned long current_addr = address;

	while (remaining > 0) {
		size_t to_write = (remaining > chunk_size) ? chunk_size : remaining;

		if (current_addr < 0x1000 || current_addr > 0x7FFFFFFFFFFF) {
			return false;
		}

		if (to_write >= 4 && fast_isMemoryTrap(current_addr)) {
			return false;
		}

		if (!pvm_write((void *)current_addr, src, to_write)) {

			if (to_write > 1) {

				for (size_t i = 0; i < to_write; i++) {
					unsigned long byte_addr = current_addr + i;
					if (byte_addr < 0x1000 || byte_addr > 0x7FFFFFFFFFFF) {
						return false;
					}

					if (fast_isMemoryTrap(byte_addr)) {
						return false;
					}
					if (!pvm_write((void *)byte_addr, src + i, 1)) {
						return false;
					}
				}
			} else {
				return false;
			}
		}

		src += to_write;
		current_addr += to_write;
		remaining -= to_write;
	}

	return true;
}

float getfloat(unsigned long addr)
{

	if (addr == 0 || addr < 0x1000 || addr > 0x7FFFFFFFFFFF || fast_isMemoryTrap(addr)) {
		return 0.0f;
	}

	float var = 0;
	if (!vm_readv(addr, &var, 4)) {
		return 0.0f;
	}
	return (var);
}

float getFloat(unsigned long addr)
{

	if (addr == 0 || addr < 0x1000 || addr > 0x7FFFFFFFFFFF || fast_isMemoryTrap(addr)) {
		return 0.0f;
	}

	float var = 0;
	if (!vm_readv(addr, &var, 4)) {
		return 0.0f;
	}
	return (var);
}

int getdword(unsigned long addr)
{

	if (addr == 0 || addr < 0x1000 || addr > 0x7FFFFFFFFFFF || fast_isMemoryTrap(addr)) {
		return 0;
	}

	int var = 0;
	if (!vm_readv(addr, &var, 4)) {
		return 0;
	}
	return (var);
}

int getDword(unsigned long addr)
{

	if (addr == 0 || addr < 0x1000 || addr > 0x7FFFFFFFFFFF || fast_isMemoryTrap(addr)) {
		return 0;
	}

	int var = 0;
	if (!vm_readv(addr, &var, 4)) {
		return 0;
	}
	return (var);
}

unsigned int getPtr32(unsigned int addr)
{

	if (addr == 0x0000000000 || addr == 0 || addr == 0x000) {
		return 0;
	}

	if (addr < 0x1000 || addr > 0x7FFFFFFF) {
		return 0;
	}

	if (fast_isMemoryTrap(addr)) {
		return 0;
	}

	if (!mem_addr_virtophy(addr)) {
		return 0;
	}

	unsigned int var = 0;
	if (!vm_readv(addr, &var, 4)) {
		return 0;
	}
	return (var);
}

unsigned long getPtr64(unsigned long addr)
{

	if (addr == 0x0000000000 || addr == 0 || addr == 0x000) {
		return 0;
	}

	if (addr < 0x1000 || addr > 0x7FFFFFFFFFFF) {
		return 0;
	}

	if (fast_isMemoryTrap(addr)) {
		return 0;
	}

	if (!mem_addr_virtophy(addr)) {
		return 0;
	}

	unsigned long var = 0;
	if (!vm_readv(addr, &var, 8)) {
		return 0;
	}
	return (var);
}

unsigned long getPtr641(unsigned long addr)
{
    unsigned long var = 0;
    vm_readv(addr, &var, 8);
    return (var);
}

bool writedword(unsigned long addr, int data)
{
	return vm_writev(addr, &data, 4);
}

bool writefloat(unsigned long addr, float data)
{
	return vm_writev(addr, &data, 4);
}

bool writedword_array(unsigned long addr, int *data, size_t count)
{
	if (data == NULL || count == 0) {
		return false;
	}
	return vm_writev(addr, data, count * sizeof(int));
}

bool writefloat_array(unsigned long addr, float *data, size_t count)
{
	if (data == NULL || count == 0) {
		return false;
	}
	return vm_writev(addr, data, count * sizeof(float));
}

bool writeint64(unsigned long addr, long long data)
{
	return vm_writev(addr, &data, 8);
}

bool writeint32(unsigned long addr, int data)
{
	return vm_writev(addr, &data, 4);
}

bool writeint16(unsigned long addr, short data)
{
	return vm_writev(addr, &data, 2);
}

bool writeint8(unsigned long addr, char data)
{
	return vm_writev(addr, &data, 1);
}

bool writestring(unsigned long addr, const char *str, size_t max_len)
{
	if (str == NULL || max_len == 0) {
		return false;
	}
	size_t len = strlen(str);
	if (len >= max_len) {
		len = max_len - 1;
	}
	return vm_writev(addr, (void *)str, len + 1);
}

int getpid(const char *packageName)
{
    int id = -1;
    DIR *dir;
    FILE *fp;
    char filename[64];
    char cmdline[64];
    struct dirent *entry;
    dir = opendir("/proc");
    while ((entry = readdir(dir)) != NULL)
    {
        id = atoi(entry->d_name);
        if (id != 0)
        {
            sprintf(filename, "/proc/%d/cmdline", id);
            fp = fopen(filename, "r");
            if (fp)
            {
                fgets(cmdline, sizeof(cmdline), fp);
                fclose(fp);
                if (strcmp(packageName, cmdline) == 0)
                {
                    return id;
                }
            }
        }
    }
    closedir(dir);
    return -1;
}

long int get_module_base(int pid, const char *module_name)
{

    FILE *fp;
    long addr = 0;
    char *pch;
    char filename[32];
    char line[1024];
    snprintf(filename, sizeof(filename), "/proc/%d/maps", pid);
    fp = fopen(filename, "r");
    if (fp != NULL)
    {
        while (fgets(line, sizeof(line), fp))
        {
            if (strstr(line, module_name))
            {
                pch = strtok(line, "-");
                addr = strtoul(pch, NULL, 16);
                if (addr == 0x8000)
                    addr = 0;
                break;
            }
        }
        fclose(fp);
    }
    return addr;
}

uintptr_t GetModuleBase(int pid, char *name, int index)
    {
        int f = 0, ii = 0, iii = 0;
        long start = 0, end = 0;
        char line[1024] = {0};
        char fname[128];
        char dname[128];
        if (strstr(name, "bss") != NULL) {
            sscanf(name, "%[^:]", dname);
            f++;
        } else {
            sprintf(dname, "%s", name);
        }
        sprintf(fname, "/proc/%d/maps", pid);
        FILE *p = fopen(fname, "r");
        if (p)
        {
            while (fgets(line, sizeof(line), p))
            {
                if (strstr(line, dname) != NULL)
                {
                    iii++;
                    if (f == 0)
                    {
                        if (iii == index)
                        {
                            if (sizeof(long) == 8) {
                                sscanf(line, "%lx-%lx", &start, &end);
                            } else {
                                sscanf(line, "%x-%x", &start, &end);
                            }
                            break;
                        }
                    } else {
                        ii++;
                    }
                }
                if (ii > 0) {
                    if (strstr(line, "[anon:.bss]") != NULL) {
                        if (sizeof(long) == 8) {
                            sscanf(line, "%lx-%lx", &start, &end);
                        } else {
                            sscanf(line, "%x-%x", &start, &end);
                        }
                        break;
                    }
                }
            }
            fclose(p);
        }
        return start;
    }

bool WriteAddress_FLOAT(unsigned long addr, float data) {
	return vm_writev(addr, &data, 4);
}

bool vm_readv_batch(unsigned long *addresses, void **buffers, size_t *sizes, size_t count)
{
	if (addresses == NULL || buffers == NULL || sizes == NULL || count == 0) {
		return false;
	}

	bool all_success = true;
	for (size_t i = 0; i < count; i++) {
		if (!vm_readv(addresses[i], buffers[i], sizes[i])) {
			all_success = false;
		}
	}

	return all_success;
}

bool vm_writev_batch(unsigned long *addresses, void **buffers, size_t *sizes, size_t count)
{
	if (addresses == NULL || buffers == NULL || sizes == NULL || count == 0) {
		return false;
	}

	bool all_success = true;
	for (size_t i = 0; i < count; i++) {
		if (!vm_writev(addresses[i], buffers[i], sizes[i])) {
			all_success = false;
		}
	}

	return all_success;
}

bool vm_read_verify(unsigned long address, void *buffer, size_t size)
{
	if (!vm_readv(address, buffer, size)) {
		return false;
	}

	return true;
}

bool vm_write_verify(unsigned long address, void *buffer, size_t size)
{
	if (!vm_writev(address, buffer, size)) {
		return false;
	}

	void *verify_buffer = malloc(size);
	if (verify_buffer == NULL) {
		return false;
	}

	bool success = vm_readv(address, verify_buffer, size);
	if (success) {
		success = (memcmp(buffer, verify_buffer, size) == 0);
	}

	free(verify_buffer);
	return success;
}

#endif

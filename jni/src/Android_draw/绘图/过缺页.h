#ifndef MEMORY_TRAP_H
#define MEMORY_TRAP_H

#pragma clang diagnostic push
#pragma ide diagnostic ignored "cppcoreguidelines-narrowing-conversions"

#include <dirent.h>
#include <cstring>
#include <cstdlib>
#include <sys/syscall.h>
#include <unistd.h>
#include <sys/uio.h>
#include <dirent.h>
#include <pthread.h>
#include <cstdio>
#include <cstdlib>
#include <sys/mman.h>
#include <ctime>
#include <cstdio>
#include <unistd.h>
#include <fcntl.h>
#include <dlfcn.h>
#include <sys/prctl.h>
#include <linux/filter.h>
#include <linux/seccomp.h>
#include <linux/ptrace.h>
int 获取页大小() {
    return getpagesize();
}

bool isMemoryTrap(uintptr_t addr) {

    if (addr < 0x10000000 || addr > 0xFFFFFFFFFF || addr % 4 != 0) {
        return false;
    }

     int pageSize = getpagesize();
    unsigned char vec = 0;
    unsigned long start = addr & (~(pageSize - 1));
#if __aarch64__

    register int64_t x8 asm("x8") = SYS_mincore;
    register int64_t x0 asm("x0") = start;
    register int64_t x1 asm("x1") = pageSize;
    register int64_t x2 asm("x2") = (int64_t)&vec;

    asm volatile("svc #0"
    : "=r"(x0)
    : "r"(x8), "0"(x0), "r"(x1), "r"(x2)
    : "memory", "cc");
#elif __arm__

    register int64_t r7 asm("r7") = SYS_mincore;
    register int64_t r0 asm("r0") = start;
    register int64_t r1 asm("r1") = pageSize;
    register int64_t r2 asm("r2") = (int64_t)&vec;

    asm volatile("swi #0"
    : "=r"(r0)
    : "r"(r7),"0"(r0),"r"(r1),"r"(r2)
    : "memory", "cc");
#endif

    return vec == 1;
}

#include <iostream>
#include <thread>

#include <sys/mman.h>
#include <csignal>
#include <csetjmp>
#include <unistd.h>
#include <jni.h>

#include "log1.h"

thread_local static sigjmp_buf sigJmp;

thread_local static int safeFlag;

struct sigaction mySigaction, oldSigaction;

bool sigInit;

static void sa_handler(int sig) {
    siglongjmp(sigJmp, 1);
}

bool sig_SEH() {
    return !sigsetjmp(sigJmp, 1);
}

bool sig_retrieve() {

    if (sigInit) return sigInit;

    mySigaction.sa_handler = sa_handler;

    sigemptyset(&mySigaction.sa_mask);
    mySigaction.sa_flags = 0;

    if (sigaction(SIGSEGV, &mySigaction, &oldSigaction)) {
        LOG("sigaction error");
    }

    return sigInit = true;
}

bool sig_restore() {

    if (!sigInit) return true;

    if (sigaction(SIGSEGV, &oldSigaction, nullptr)) {
        LOG("sigaction error");
    }

    return sigInit = false;
}

size_t PAGE_SIZE_ = sysconf(_SC_PAGESIZE);
size_t PAGE_MASK_ = ~(PAGE_SIZE_ - 1);

bool IsReadMem(uint64_t add, size_t len) {

    u_char vec;
    uint64_t base;

    base= add & PAGE_MASK_;
    mincore((void *)base, PAGE_SIZE_, &vec);
    if ((vec & 1) != 1) return false;

    base= (add + len) & PAGE_MASK_;
    mincore((void *)base, PAGE_SIZE_, &vec);
    if ((vec & 1) != 1) return false;

    return true;

}

bool Protect(uint64_t add, size_t len) {
    uint64_t base = add & PAGE_MASK_;

    len = ((add - base + len + PAGE_SIZE_ - 1) / PAGE_SIZE_) * PAGE_SIZE_;

    if (mprotect((void *)base, len, PROT_READ | PROT_WRITE | PROT_EXEC) == 0) {
        return true;
    }

    return false;
}

void MemCpy(void *dst, void *src, size_t copy_amount) {

    if (sig_SEH() &&
        IsReadMem((uint64_t) src, copy_amount)) {

        if (safeFlag & 1) {
            if (!Protect((uint64_t) dst, copy_amount)) {
                LOG("bad dst:%p ", dst);
                return;
            }
        }

        if (safeFlag & 2) {
            if (!Protect((uint64_t) src, copy_amount)) {
                LOG("bad src:%p ", src);
                return;
            }
        }

        memmove(dst, src, copy_amount);

    } else {
        LOG("bad src:%p dst:%p size%p", src, dst, (void *)copy_amount);
    }

}

template<typename T>
T Read(uint64_t add) {
    T buf{};
    MemCpy(&buf, (void *)add, sizeof(T));
    return buf;
}

uint8_t ReadUInt8(uint64_t add) {
    return Read<uint8_t>(add);
}

uint16_t ReadUInt16(uint64_t add) {
    return Read<uint16_t>(add);
}

uint32_t ReadUInt(uint64_t add) {
    return Read<uint32_t>(add);
}

uint64_t ReadUInt64(uint64_t add) {
    return Read<uint64_t>(add);
}

float ReadFloat(uint64_t add) {
    return Read<float>(add);
}

double ReadDouble(uint64_t add) {
    return Read<double>(add);
}

template<typename T>
void Write(uint64_t add, T buf) {

    MemCpy((void *)add, &buf, sizeof(T));
}

void WriteUInt8(uint64_t add, uint8_t buf) {
    Write(add, buf);
}

void WriteUInt16(uint64_t add, uint16_t buf) {
    Write(add, buf);
}

void WriteUInt(uint64_t add, uint32_t buf) {
    Write(add, buf);
}

void WriteUInt64(uint64_t add, uint64_t buf) {
    Write(add, buf);
}

void WriteFloat(uint64_t add, float buf) {
    Write(add, buf);
}

void WriteDouble(uint64_t add, double buf) {
    Write(add, buf);
}

void SetMenSafe_OFF() {
    safeFlag = 0;
}

void SetMenSafe_DST() {
    safeFlag = 1;
}

void SetMenSafe_SRC() {
    safeFlag = 2;
}

void SetMenSafe() {
    safeFlag = 1 | 2;
}

#pragma clang diagnostic pop

#endif

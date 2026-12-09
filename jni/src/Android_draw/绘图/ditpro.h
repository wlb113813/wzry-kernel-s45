#include <stdio.h>
#include <sys/syscall.h>
#include <stdbool.h>

extern pid_t 进程;
struct uct{
	int read_write;
	int pid;
	uintptr_t addr;
	void *buffer;
	size_t size;
	int wendi;
};

bool Dread(uintptr_t addr,void *buffer,size_t size){
	struct uct ptr;
	ptr.read_write = 0x400;
	ptr.addr = addr;
	ptr.buffer = buffer;
	ptr.wendi = 616;
    ptr.pid = 进程;
    ptr.size = size;

	if(syscall(SYS_lookup_dcookie,&ptr)){

		return false;
	}
	return true;
}

bool Writedit(uintptr_t addr,void *buffer,size_t size){
	struct uct ptr;
	ptr.read_write = 0x200;
	ptr.addr = addr;
	ptr.buffer = buffer;
	ptr.wendi = 616;
    ptr.pid = 进程;
    ptr.size = size;

	if(syscall(SYS_lookup_dcookie,&ptr)){
		return false;
	}
	return true;
}

long getPtr(long addr){
    long Value;
    if(!Dread(addr,&Value,sizeof(Value)))
        return 0;
    return Value;
}

float getFloat(long addr){
    float Value;
    if(!Dread(addr,&Value,sizeof(Value)))
        return 0;
    return Value;
}
int getInt(long addr){
    int Value;
    if(!Dread(addr,&Value,sizeof(Value)))
        return 0;
    return Value;
}

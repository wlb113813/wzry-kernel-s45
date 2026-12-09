#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/fcntl.h>
#include <sys/ioctl.h>
#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <sys/stat.h>
#include <string.h>
#include <time.h>
#include<ctype.h>
#include <android/input.h>
#include <linux/input.h>
#include <android/keycodes.h>
#include <algorithm>
#include <unistd.h>
#include <regex>
#include <iostream>
#include <fstream>
#include <sstream>
#include <sys/fcntl.h>
#include <sys/ioctl.h>
#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <sys/stat.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include <string.h>
#include <time.h>
#include <linux/kdev_t.h>
#include <sys/sysmacros.h>
#include <sys/wait.h>
#include <vector>
#include "过缺页.h"
#include "ditpro.h"
#include "纯C读写.h"
#include "TwT_kernel.h"
#include "Paradise.h"
#include "../RuntimePaths.h"
#define getFloat p2_getFloat
#include "../tool/kernel.h"
#undef getFloat
using namespace std;

// 已移除: KPM Driver(driver.a) + 橘子6.0 OrangeKernel(OrangeKernel.a) — 不再随项目分发

int 驱动状态;
extern int Drivermodel;

class c_driver {
private:

	int has_upper = 0;
	int has_lower = 0;
	int has_symbol = 0;
	int has_digit = 0;
	int fd;
	pid_t 进程;

	TwT_driver* twt_driver;

	Paradise_hook_driver* paradise_driver;

    // 项目 2 驱动实现（按项目 2 的 ABI/静态库对接）
    Driver* kma_driver;
    LinYu_Kernel* linyu_driver;
    twtDriver* twt_driver_v2;
    class paradise_driver* paradise_driver_v2;
    std::unique_ptr<DitProDriver> ditpro_driver;
    int backend_driver_value;

	typedef struct _DEVNAME {
		int ID;
		std::string name;
	} Devname;

	typedef struct _COPY_MEMORY {
		pid_t pid;
		uintptr_t addr;
		void* buffer;
		size_t size;
	} COPY_MEMORY, * PCOPY_MEMORY;

	typedef struct _MODULE_BASE {
		pid_t pid;
		char* name;
		uintptr_t 基址头;
	} MODULE_BASE_TYPE, * PMODULE_BASE;

        int OP_INIT_KEY = 0x800;
		int OP_READ_MEM = 0x801;
		int OP_WRITE_MEM = 0x802;
		int OP_MODULE_BASE = 0x803;
        int OP_HIDE_PROCESS     = 0x804;
        int OP_PID_HIDE_PROCESS = 0x805;
        int OP_GET_PROCESS_PID  = 0x806;

	int symbol_file(const char* filename) {
		int length = strlen(filename);
		for (int i = 0; i < length; i++) {
			if (isupper(filename[i])) {
				has_upper = 1;
			}
			else if (islower(filename[i])) {
				has_lower = 1;
			}
			else if (ispunct(filename[i])) {
				has_symbol = 1;
			}
			else if (isdigit(filename[i])) {
				has_digit = 1;
			}
		}

		return has_upper && has_lower && !has_symbol && !has_digit;
	}

	std::string devives_name;
	typedef void (*init) (const char* name, pid_t pid);
	typedef void (*driverclose) (void);
	typedef uintptr_t(*base) (char* name);
	typedef bool(*OxRead) (uintptr_t addr, void* buffer, size_t size);
	typedef bool(*OxWrite) (uintptr_t addr, void* buffer, size_t size);

	init initialkernel;
	base get_module_baseN;
	OxRead Read;
	OxWrite Write;
	driverclose Closedriver;
	void* handle;

	void init_oxdriver()
	{

		char cmd[256];
		snprintf(cmd, sizeof(cmd), "cd /data/local/tmp");
		system(cmd);

		handle = dlopen("./liboxmem.so", RTLD_LAZY);

		if (!handle)
		{

			printf("Error: %s\n", dlerror());
		}
		initialkernel = (init)dlsym(handle, "_Z13initialkernelPKci");
		if (!initialkernel)
		{
			printf("Error: %s\n", dlerror());
			dlclose(handle);
		}
		get_module_baseN = (base)dlsym(handle, "_Z15get_module_basePc");
		if (!get_module_baseN)
		{
			printf("Error: %s\n", dlerror());
			dlclose(handle);
		}
		Read = (OxRead)dlsym(handle, "_Z4ReadmPvm");
		if (!Read)
		{
			printf("Error: %s\n", dlerror());
			dlclose(handle);
		}
		Write = (OxRead)dlsym(handle, "_Z5WritemPvm");
		if (!Write)
		{
			printf("Error: %s\n", dlerror());
			dlclose(handle);
		}
		Closedriver = (driverclose)dlsym(handle, "_Z14close_c_driverv");
		if (!Closedriver)
		{
			printf("Error: %s\n", dlerror());
			dlclose(handle);
		}

	}

	char *driver_path()
	{

		const char *dev_path = "/dev";
		DIR *dir = opendir(dev_path);
		if (dir == NULL)
		{
			printf("\033[31m;1m [!] failed to open /dev \033[0m\n");
			return NULL;
		}

		const std::vector<std::string> excluded_names = {
			"binder", "common", "ashmem", "stdin", "stdout", "stderr"};

		struct dirent *entry;
		char *file_path = NULL;
		while ((entry = readdir(dir)) != NULL)
		{
			const char *current_name = entry->d_name;

			if (strcmp(current_name, ".") == 0 || strcmp(current_name, "..") == 0)
			{
				continue;
			}

			if (strstr(current_name, "gpiochip") != NULL ||
				strchr(current_name, '_') != NULL ||
				strchr(current_name, '-') != NULL ||
				strchr(current_name, ':') != NULL)
			{
				continue;
			}

			bool is_excluded = false;
			for (const auto &name : excluded_names)
			{
				if (strcmp(current_name, name.c_str()) == 0)
				{
					is_excluded = true;
					break;
				}
			}
			if (is_excluded)
			{
				continue;
			}

			size_t path_length = strlen(dev_path) + strlen(current_name) + 2;
			file_path = (char *)malloc(path_length);
			if (!file_path)
				continue;

			snprintf(file_path, path_length, "%s/%s", dev_path, current_name);

			struct stat file_info;
			if (stat(file_path, &file_info) < 0)
			{
				free(file_path);
				file_path = NULL;
				continue;
			}

			if (S_ISCHR(file_info.st_mode) || S_ISBLK(file_info.st_mode))
			{
				if (localtime(&file_info.st_ctime)->tm_year + 1900 <= 1980)
				{
					free(file_path);
					file_path = NULL;
					continue;
				}

				if (file_info.st_atime == file_info.st_ctime &&
					file_info.st_size == 0 &&
					file_info.st_gid == 0 &&
					file_info.st_uid == 0 &&
					strlen(current_name) == 6)
				{
					closedir(dir);
					return file_path;
				}
			}

			free(file_path);
			file_path = NULL;
		}

		closedir(dir);
		return NULL;
	}

char* qx10()
{
    const char* command = "dir=$(ls -l /proc/*/exe 2>/dev/null | grep -E '/data/ | \\(deleted\\)' | sed 's/ /\\n/g' | grep '/proc' | sed 's/\\/[^/]*$//g');for dir in $dir; do sbwj=$(head -n 1 \"$dir/comm\");open_file=\"\";for file in \"$dir\"/fd/*; do link=$(readlink \"$file\");if [[ \"$link\" == \"/dev/$sbwj (deleted)\" ]]; then open_file=\"$file\";break;fi;done;if [[ -n \"$open_file\" ]]; then nhjd=$(echo \"$open_file\");sbid=$(ls -L -l \"$nhjd\" | sed 's/\\([^,]*\\).*/\\1/' | sed 's/.*root //');echo \"/dev/$sbwj\";rm -rf \"/dev/$sbwj\";mknod \"/dev/$sbwj\" c \"$sbid\" 0;break;fi;done";

    FILE* file = popen(command, "r");
    if (file == NULL) {
        return NULL;
    }
    static char result[512];
    if (fgets(result, sizeof(result), file) == NULL) {
        return NULL;
    }
    pclose(file);
    result[strlen(result) - 1] = '\0';
    return result;
}

	int open_driver2() {

		char* dev_path3 = qx10();
		if (dev_path3 != NULL) {
			fd = open(dev_path3, O_RDWR);
			if (fd > 0) {

				unlink(dev_path3);

				return 1;
			}
		}
		return -1;
	}
	static int isa_event_device(const struct dirent* dir) {
		char buffer[128];
		ssize_t len = readlink(("/proc/" + std::string(dir->d_name) + "/exe").c_str(), buffer, sizeof(buffer) - 1);
		if (len != -1) buffer[len] = '\0';
		return strstr(buffer, "(deleted)") != NULL;
	}

	std::string getDevice() {
		auto start = std::chrono::high_resolution_clock::now();
		struct dirent** namelist;
		int ndev = scandir("/proc", &namelist, isa_event_device, alphasort);
		if (ndev <= 0) {
			return "";
		}
		char fname[64];
		char buffer[128];
		ssize_t len = readlink(("/proc/" + std::string(namelist[0]->d_name) + "/exe").c_str(), buffer, sizeof(buffer) - 1);
		if (len != -1) { buffer[len] = '\0'; }
		std::string line(buffer);
		std::regex pattern(R"(/data/(\w{6})+ \(deleted\))");
		std::smatch matches;
		if (std::regex_search(line, matches, pattern)) {

			matches[1].str().erase(0, matches[1].str().find_first_not_of(" \n\r\t\f\v"));

			matches[1].str().erase(matches[1].str().find_last_not_of(" \n\r\t\f\v") + 1);

			free(namelist[0]);
			auto speed = std::chrono::high_resolution_clock::now();
			float speed_ns = std::chrono::duration_cast<std::chrono::milliseconds>(speed - start).count();

			return "/proc/" + matches.str(1);
		}
		free(namelist[0]);
		return "";
	}

    char *find_driver_path() {

    DIR *dr = opendir("/proc");
    if (!dr) {
      perror("节点打开失败/proc");
      return NULL;
    }

    struct dirent *de;
    char *driver_path = NULL;
    while ((de = readdir(dr)) != NULL) {
      if (strlen(de->d_name) != 6 || !isdigit(de->d_name[0])) continue;

      char tmp_path[128];
      snprintf(tmp_path, sizeof(tmp_path), "/proc/%s", de->d_name);
      struct stat sb;
      if (stat(tmp_path, &sb) == 0 && S_ISREG(sb.st_mode)) {
        driver_path = strdup(tmp_path);
        break;
      }
    }

    if (!driver_path) {
        printf("没有在 /proc 目录中找到驱动\n");
    }

    return driver_path;
    }

    char *driver_path_RT() {
    struct dirent *de;
    DIR *dr = opendir("/proc");
    char *device_path = NULL;

    if (dr == NULL) {
      printf("Could not open /proc directory");
      return NULL;
    }

    while ((de = readdir(dr)) != NULL) {
      if (strlen(de->d_name) != 6 || strcmp(de->d_name, "NVTSPI") == 0 || strcmp(de->d_name, "ccci_log") == 0 || strcmp(de->d_name, "aputag") == 0 || strcmp(de->d_name, "asound") == 0 || strcmp(de->d_name, "clkdbg") == 0 || strcmp(de->d_name, "crypto") == 0 || strcmp(de->d_name, "modules") == 0 || strcmp(de->d_name, "mounts") == 0 || strcmp(de->d_name, "pidmap") == 0 || strcmp(de->d_name, "phoenix") == 0 || strcmp(de->d_name, "uptime") == 0 || strcmp(de->d_name, "vmstat") == 0) {
        continue;
      }
      int is_valid = 1;
      for (int i = 0; i < 6; i++) {
        if (!isalnum(de->d_name[i])) {
          is_valid = 0;
          break;
        }
      }
        if (is_valid) {
            device_path = (char*)malloc(11 + strlen(de->d_name));
            sprintf(device_path, "/proc/%s", de->d_name);
            struct stat sb;
            if (stat(device_path, &sb) == 0 && S_ISREG(sb.st_mode)) {
                break;
            } else {
                free(device_path);
                device_path = NULL;
            }
        }
    }
    puts(device_path);
    closedir(dr);
    return device_path;
  }

char *execCom(const char *shell)
    {
        FILE *fp = popen(shell, "r");
        if (fp == NULL)
            return NULL;

        char buffer[256];
        char *result = NULL;
        size_t result_size = 0;
        size_t buffer_size = 0;

        while (fgets(buffer, sizeof(buffer), fp) != NULL)
        {
            size_t len = strlen(buffer);
            char *new_result = (char *)realloc(result, result_size + len + 1);
            if (new_result == NULL)
            {
                if (result) free(result);
                pclose(fp);
                return NULL;
            }
            result = new_result;
            strcpy(result + result_size, buffer);
            result_size += len;
        }

        if (pclose(fp) != 0)
        {
            free(result);
            return NULL;
        }

        return result;
    };
void QX12_8() {
        char filePath[15];
        char filePath1[10];
        string output = execCom("ls -l /proc/*/exe 2>/dev/null | grep -E \"/data/[a-z]{6} \\(deleted\\)\"");
        sscanf(output.c_str(), "%*[^/]/proc/%*[^/]/exe -> /data/%6s (deleted)", &filePath1);
        snprintf(filePath, sizeof(filePath), "/proc/%s", filePath1);
        fd = open(filePath, O_RDWR);
    }
public:

	c_driver() : fd(-1), OP_READ_MEM(0x801), OP_WRITE_MEM(0x802), twt_driver(nullptr), paradise_driver(nullptr),
        kma_driver(nullptr), linyu_driver(nullptr), twt_driver_v2(nullptr), paradise_driver_v2(nullptr),
        ditpro_driver(nullptr), backend_driver_value(-1) {

        runtime_paths::EnsureRuntimeDirectories();
        loadConfig();
        saveConfig();

        if (Drivermodel == 2 || Drivermodel == 4) {
            OP_READ_MEM = 601;
            OP_WRITE_MEM = 602;
        }

	printf("c_driver构造完成，等待驱动选择...\n");
	}

    static bool isProject2DriverValue(int value) {
        // 7/8 是项目 1 原有的 TwT/Paradise 选项，也统一切换到项目 2 的新版 ABI。
        return (value >= 7 && value <= 18);
    }

    static int project2BackendValue(int value) {
        switch (value) {
            case 7:  return 7;   // 兼容旧配置中的 TwT
            case 8:  return 16;  // 兼容旧配置中的 Paradise
            case 9:  return 6;   // Kma 硬件读取
            case 10: return 10;  // Kma 内核读取
            case 11: return 14;  // Kma 无缓存读取
            case 12: return 12;  // DitPro KPM
            case 13: return 15;  // DitPro KO
            case 14: return 8;   // LinYu 普通
            case 15: return 9;   // LinYu 安全
            case 16: return 11;  // LinYu 快速
            case 17: return 16;  // Paradise
            case 18: return 7;   // TwT
            default: return -1;
        }
    }

    bool initializeProject2Driver() {
        if (backend_driver_value == project2BackendValue(Drivermodel) &&
            (kma_driver || linyu_driver || twt_driver_v2 || paradise_driver_v2 || ditpro_driver))
            return true;
        backend_driver_value = project2BackendValue(Drivermodel);
        try {
            switch (backend_driver_value) {
                case 6:
                case 10:
                case 14:
                    kma_driver = new Driver();
                    return kma_driver != nullptr;
                case 7:
                    twt_driver_v2 = new twtDriver();
                    return twt_driver_v2 != nullptr;
                case 8:
                case 9:
                case 11:
                    linyu_driver = new LinYu_Kernel((char*)"yazi", (char*)"282145762qq");
                    return linyu_driver != nullptr;
                case 12:
                case 15:
                    {
                    const int input = (backend_driver_value == 15) ? 1 : 0;
                    pid_t probe = fork();
                    if (probe == 0) {
                        DitProDriver test;
                        test.DriverInput = input;
                        test.start_drivers(input);
                        _exit(0);
                    }
                    if (probe < 0) return false;
                    int status = 0;
                    if (waitpid(probe, &status, 0) < 0 || !WIFEXITED(status) || WEXITSTATUS(status) != 0)
                        return false;
                    ditpro_driver = std::make_unique<DitProDriver>();
                    ditpro_driver->DriverInput = input;
                    ditpro_driver->start_drivers(ditpro_driver->DriverInput);
                    return true;
                    }
                case 16:
                    paradise_driver_v2 = new class paradise_driver();
                    return paradise_driver_v2 != nullptr;
                default:
                    return false;
            }
        } catch (...) {
            return false;
        }
    }

	bool initializeDriver() {
        printf("开始初始化驱动，类型: %d\n", Drivermodel);

        if (isProject2DriverValue(Drivermodel)) {
            const bool ok = initializeProject2Driver();
            printf("项目2驱动初始化%s: %d\n", ok ? "成功" : "失败", Drivermodel);
            return ok;
        }

        runtime_paths::EnsureRuntimeDirectories();
        loadConfig();
        saveConfig();

        if (Drivermodel == 2) {
            OP_READ_MEM = 601;
            OP_WRITE_MEM = 602;
        }

        if(Drivermodel == 0)
        {

        char *device_name = driver_path();
		fd = open(device_name, O_RDWR);

		if (fd == -1)
		{
			printf("\033[31m;1m [!] failed to open %s | fd: -1 \033[0m\n", device_name);
			free(device_name);
			exit(0);
		}

		printf("\033[33m;1m [-] driver path: %s | fd: %d \033[0m\n", device_name, fd);
		free(device_name);
        }
        if(Drivermodel == 1)
        {

			char *device_name = qx10();

            if (device_name == NULL) {
            device_name = driver_path_RT();
			if (device_name != NULL) {
			fd = open(device_name, O_RDWR);
			if (fd > 0) {

			}
			else
			{
				perror("[-] PROC驱动失败");
				saveConfig();
				return false;
			}
			}
            }
			else
			{
				fd = open(device_name, O_RDWR);
				unlink(device_name);

			}

            if (fd == -1) {
            perror("[-] PROC驱动失败2");
            return false;
            }

        }
        if(Drivermodel == 2)
        {
        fd = socket(AF_INET, SOCK_DGRAM, 0);
        if (fd == -1) {
            perror("[-] hook 驱动打开失败");
            saveConfig();
            return false;
        }
        }
        if(Drivermodel == 3)
        {
        printf("启用Dit驱动读写\n");
        }
        if(Drivermodel == 4)
        {
        printf("启用系统读写\n");
        }
        if(Drivermodel == 5)
        {
            printf("[-] KMP驱动(driver.a)已移除, 请改用其他驱动\n");
            return false;
        }

        if(Drivermodel == 6)
        {
            printf("[-] 橘子6.0驱动(OrangeKernel.a)已移除, 请改用其他驱动\n");
            return false;
        }

        if(Drivermodel == 7)
        {
        printf("启用TwT驱动读写\n");
        twt_driver = new TwT_driver();
        if (!twt_driver || !twt_driver->isInitialized()) {
            printf("[-] TwT驱动创建或初始化失败\n");
            if (twt_driver) {
                delete twt_driver;
                twt_driver = nullptr;
            }
            return false;
        }

        if (进程 > 0) {
            twt_driver->initialize(进程);
            printf("[+] TwT驱动PID初始化完成: %d\n", 进程);
        }
        }

        if(Drivermodel == 8)
        {
        printf("启用Paradise驱动读写\n");
        try {
            paradise_driver = new Paradise_hook_driver();
            if (!paradise_driver) {
                printf("[-] Paradise驱动创建失败\n");
                return false;
            }

            if (进程 > 0) {
                paradise_driver->initialize(进程);
                printf("[+] Paradise驱动PID初始化完成: %d\n", 进程);
            }
        } catch (...) {
            printf("[-] Paradise驱动初始化异常\n");
            if (paradise_driver) {
                delete paradise_driver;
                paradise_driver = nullptr;
            }
            return false;
        }
        }

        printf("驱动初始化完成: %s\n", getDriverTypeName(Drivermodel));
        return true;
    }

    const char* getDriverTypeName(int type) {
        switch(type) {
            case 0: return "Dev驱动";
            case 1: return "Proc驱动";
            case 2: return "HOOK驱动";
            case 3: return "DitPro驱动";
            case 4: return "纯C读写";
            case 5: return "KPM驱动(已移除)";
            case 6: return "橘子6.0驱动(已移除)";
            case 7: return "TwT驱动";
            case 8: return "Paradise驱动";
            default: return "未知驱动";
        }
    }

	~c_driver() {

        delete kma_driver;
        kma_driver = nullptr;
        delete linyu_driver;
        linyu_driver = nullptr;
        delete twt_driver_v2;
        twt_driver_v2 = nullptr;
        delete paradise_driver_v2;
        paradise_driver_v2 = nullptr;
        ditpro_driver.reset();

		if (fd > 0)
		{
			close(fd);
			Closedriver();
		}

		if (twt_driver) {
			delete twt_driver;
			twt_driver = nullptr;
		}

		if (paradise_driver) {
			delete paradise_driver;
			paradise_driver = nullptr;
		}

	}

	void 初始化(pid_t 进程) {
		this->进程 = 进程;

        if (isProject2DriverValue(Drivermodel)) {
            if (!initializeProject2Driver()) return;
            switch (backend_driver_value) {
                case 6: case 10: case 14:
                    kma_driver->initpid(进程);
                    break;
                case 7:
                    twt_driver_v2->initialize(进程);
                    break;
                case 8: case 9: case 11:
                    linyu_driver->initialize(进程);
                    break;
                case 12: case 15:
                    ditpro_driver->init_pid(进程);
                    break;
                case 16:
                    paradise_driver_v2->initialize(进程);
                    break;
            }
            return;
        }

		if (Drivermodel == 7 && twt_driver) {
			twt_driver->initialize(进程);
		}

		if (Drivermodel == 8 && paradise_driver) {
			paradise_driver->initialize(进程);
		}
	}

	bool 读取(uintptr_t 地址, void* buffer, size_t size) {

        if (isProject2DriverValue(Drivermodel)) {
            switch (backend_driver_value) {
                case 6: case 10: case 14:
                    return kma_driver && kma_driver->read(地址, buffer, size);
                case 7:
                    return twt_driver_v2 && twt_driver_v2->read(地址, buffer, size);
                case 8:
                    return linyu_driver && linyu_driver->read(地址, buffer, size);
                case 9:
                    return linyu_driver && linyu_driver->read_safe(地址, buffer, size);
                case 11:
                    return linyu_driver && linyu_driver->read_fast(地址, buffer, size);
                case 12: case 15:
                    return ditpro_driver && ditpro_driver->read(地址, buffer, size);
                case 16:
                    return paradise_driver_v2 && paradise_driver_v2->read(地址, buffer, size);
            }
            return false;
        }

		if (Drivermodel == 4)
		{
			return vm_readv(地址, buffer, size);
		}

		if (Drivermodel == 8 && paradise_driver)
		{
			return paradise_driver->read(地址, buffer, size);
		}

		COPY_MEMORY cm;
		cm.pid = this->进程;
		cm.addr = 地址;
		cm.buffer = buffer;
		cm.size = size;

		if (ioctl(fd, OP_READ_MEM, &cm) != 0) {
			return false;
		}

		return true;
	}

	bool 写入(uintptr_t 地址, void* buffer, size_t size) {

        if (isProject2DriverValue(Drivermodel)) {
            switch (backend_driver_value) {
                case 6: case 10: case 14:
                    return kma_driver && kma_driver->write(地址, buffer, size);
                case 7:
                    return twt_driver_v2 && twt_driver_v2->write(地址, buffer, size);
                case 8: case 9: case 11:
                    return linyu_driver && linyu_driver->write(地址, buffer, size);
                case 12: case 15:
                    return ditpro_driver && ditpro_driver->write(地址, buffer, size);
                case 16:
                    return paradise_driver_v2 && paradise_driver_v2->write(地址, buffer, size);
            }
            return false;
        }

		if (Drivermodel == 4)
		{
			return vm_writev(地址, buffer, size);
		}

		if (Drivermodel == 8 && paradise_driver)
		{
			return paradise_driver->write(地址, buffer, size);
		}

		COPY_MEMORY cm;
		cm.pid = this->进程;
		cm.addr = 地址;
		cm.buffer = buffer;
		cm.size = size;
		if (ioctl(fd, OP_WRITE_MEM, &cm) != 0) {

			return false;

		}
		return true;
	}

	template < typename T > T read(uintptr_t addr)
	{
		T res;
		if (Drivermodel)
		{
			if (Read(addr, &res, sizeof(T)))
				return res;
		}
		return{};
	}

	template < typename T > bool write(uintptr_t addr, T value)
	{
		if (Drivermodel)
		{
			return Write(addr, &value, sizeof(T));
		}
	}

	template < typename T > T 读取(uintptr_t 地址) {
		if (isProject2DriverValue(Drivermodel)) {
            T res{};
            if (backend_driver_value == 6) return kma_driver ? kma_driver->read_safe<T>(地址) : T{};
            if (backend_driver_value == 10) return kma_driver ? kma_driver->read<T>(地址) : T{};
            if (backend_driver_value == 14) return kma_driver ? kma_driver->read_nocache<T>(地址) : T{};
            if (backend_driver_value == 7) return twt_driver_v2 ? twt_driver_v2->read<T>(地址) : T{};
            if (backend_driver_value == 8) return linyu_driver ? linyu_driver->read<T>(地址) : T{};
            if (backend_driver_value == 9) return linyu_driver ? linyu_driver->read_safe<T>(地址) : T{};
            if (backend_driver_value == 11) return linyu_driver ? linyu_driver->read_fast<T>(地址) : T{};
            if (backend_driver_value == 12 || backend_driver_value == 15) return ditpro_driver ? ditpro_driver->read<T>(地址) : T{};
            if (backend_driver_value == 16) return paradise_driver_v2 ? paradise_driver_v2->read<T>(地址) : T{};
            return res;
        }
		T res;
		if (Drivermodel == 3)
		{
		    long Value;
            if(!Dread(地址,&Value,sizeof(Value)))
            return 0;
            return Value;
		}

		if (Drivermodel == 7)
		{
			return twt_driver->read<T>(地址);
		}

		if (Drivermodel == 8)
		{
			return paradise_driver->read<T>(地址);
		}

		if(Drivermodel != 4 && Drivermodel != 3 && Drivermodel != 7 && Drivermodel != 8)
		{
            if (this->读取(地址, &res, sizeof(T)))
				return res;
			return {};

		}

		if(Drivermodel == 4)
		{
	    vm_readv(地址, &res, sizeof(T));
	    return res;
		}

	}

	template < typename T > bool 写入(uintptr_t 地址, T value) {
		if (isProject2DriverValue(Drivermodel)) {
            if (backend_driver_value == 6 || backend_driver_value == 10 || backend_driver_value == 14)
                return kma_driver && kma_driver->write<T>(地址, value);
            if (backend_driver_value == 7)
                return twt_driver_v2 && twt_driver_v2->write(地址, &value, sizeof(T));
            if (backend_driver_value == 8 || backend_driver_value == 9 || backend_driver_value == 11)
                return linyu_driver && linyu_driver->write<T>(地址, value);
            if (backend_driver_value == 12 || backend_driver_value == 15)
                return ditpro_driver && ditpro_driver->write<T>(地址, value);
            if (backend_driver_value == 16)
                return paradise_driver_v2 && paradise_driver_v2->write<T>(地址, value);
            return false;
        }
		if (Drivermodel == 3)
		{

			return Writedit(地址, &value, sizeof(T));
		}

		if (Drivermodel == 4)
		{
			return vm_writev(地址, &value, sizeof(T));
		}

		if (Drivermodel == 7)
		{

			return false;
		}

		if (Drivermodel == 8)
		{
			return paradise_driver->write<T>(地址, value);
		}

		if(Drivermodel != 4 && Drivermodel != 3 && Drivermodel != 7 && Drivermodel != 8)
		{

			return this->写入(地址, &value, sizeof(T));
		}

		return false;
	}

	long 读取指针(long 地址) {
		unsigned long var = 0;
		var = this->读取<long>(地址);
		// S44 修正: 与 QY ptrMask 对齐 = 48-bit (& 0xFFFFFFFFFFFF), 屏蔽 ARM64 TBI tag/PAC 高位。
		// 老 40-bit (% 0x10000000000) 在 S43 撞巧合能跑, S44 因为 ASLR 让指针用到第 40-47 bit
		// 整条链会被砍高 8 bit → 全读 0/野指针, 表现为悬浮窗 UI 在但读不到游戏数据。
		var = var & 0xFFFFFFFFFFFFULL;
		return (var);
	}

	float 读取浮点数(long 地址) {
		float var;
		if (Drivermodel == 3)
		{
        float Value;
        if(!Dread(地址,&Value,sizeof(Value)))
        return 0;
        return Value;
		}
		else if (Drivermodel == 7)
		{
			return twt_driver->read<float>(地址);
		}
		else if (Drivermodel == 8)
		{
			return paradise_driver->read<float>(地址);
		}
		else
		{
		var = this->读取<float>(地址);
		return (var);
		}
		return {};
	}

	int 读取整数(unsigned long 地址) {
		int 数据;
		if (Drivermodel == 3)
		{
        if(!Dread(地址,&数据,sizeof(数据)))
        return 0;
        return 数据;
		}
		else if (Drivermodel == 7)
		{
			return twt_driver->read<int>(地址);
		}
		else if (Drivermodel == 8)
		{
			return paradise_driver->read<int>(地址);
		}
		else
		{
		数据 = this->读取<int>(地址);
		return (数据);
		}
	}

	void 写入浮点数(unsigned long 地址, float 数据) {

		if (isMemoryTrap(地址) == 1) {
			return;
		}

        if (Drivermodel == 3)
		{
        Writedit(地址,&数据,4);
		}
		else if (Drivermodel == 7)
		{

		}
		else if (Drivermodel == 8)
		{
			paradise_driver->write<float>(地址, 数据);
		}
		else if(Drivermodel != 4 && Drivermodel != 3 && Drivermodel != 7 && Drivermodel != 8)
		{

		this->写入(地址, &数据);
		}
		else if (Drivermodel == 4)
		{
		writefloat(地址, 数据);
		}
	}

	void 写入D类内存(unsigned long 地址, int 数据) {
		if (isMemoryTrap(地址) == 1) {
			return;
		}
		if (Drivermodel == 3)
		{
        Writedit(地址,&数据,4);
		}
		else if (Drivermodel == 7)
		{

		}
		else if (Drivermodel == 8)
		{
			paradise_driver->write<int>(地址, 数据);
		}
		else if(Drivermodel != 4 && Drivermodel != 3 && Drivermodel != 8)
		{
		this->写入(地址, &数据);
		}
		else if (Drivermodel == 4)
		{
		writedword(地址, 数据);
		}
	}

	pid_t 获取进程(char* name) {
		if (isProject2DriverValue(Drivermodel)) {
            if (backend_driver_value == 6 || backend_driver_value == 10 || backend_driver_value == 14)
                return kma_driver ? kma_driver->get_pid(name) : 0;
            if (backend_driver_value == 7)
                return twt_driver_v2 ? twt_driver_v2->get_name_pid(name) : 0;
            if (backend_driver_value == 8 || backend_driver_value == 9 || backend_driver_value == 11)
                {
                    FILE* fp = popen((std::string("pidof ") + name).c_str(), "r");
                    pid_t p = 0;
                    if (fp) { fscanf(fp, "%d", &p); pclose(fp); }
                    return p;
                }
            if (backend_driver_value == 12 || backend_driver_value == 15)
                return ditpro_driver ? ditpro_driver->getPid(name) : 0;
            if (backend_driver_value == 16)
                return paradise_driver_v2 ? paradise_driver_v2->get_pid(name) : 0;
        }

		if (Drivermodel == 7 && twt_driver) {
			pid_t pid = twt_driver->get_name_pid(name);
			if (pid > 0) {
				return pid;
			}
		}

		if (Drivermodel == 8 && paradise_driver) {
			pid_t pid = paradise_driver->get_pid(name);
			if (pid > 0) {
				return pid;
			}
		}

		FILE* fp;
		pid_t 进程;
		char cmd[0x100] = "pidof ";
		strcat(cmd, name);
		fp = popen(cmd, "r");
		fscanf(fp, "%d", &进程);
		pclose(fp);
		return 进程;
	}

	uintptr_t 获取基址头(char* name) {
		if (isProject2DriverValue(Drivermodel)) {
            if (backend_driver_value == 6 || backend_driver_value == 10 || backend_driver_value == 14)
                return kma_driver ? kma_driver->get_module_base(进程, name) : 0;
            if (backend_driver_value == 7)
                return twt_driver_v2 ? twt_driver_v2->get_module_base(name) : 0;
            if (backend_driver_value == 8 || backend_driver_value == 9 || backend_driver_value == 11)
                return linyu_driver ? linyu_driver->Get_ModuleBase(name) : 0;
            if (backend_driver_value == 12 || backend_driver_value == 15)
                return ditpro_driver ? ditpro_driver->getBase(进程, name) : 0;
            if (backend_driver_value == 16)
                return paradise_driver_v2 ? paradise_driver_v2->get_module_base(name) : 0;
        }
		if (Drivermodel == 7)
		{
			return twt_driver->get_module_base(name);
		}

		if (Drivermodel == 8)
		{
			return paradise_driver->get_module_base(name);
		}

		MODULE_BASE_TYPE mb;
		char buf[0x100];
		strcpy(buf, name);
		mb.pid = this->进程;
		mb.name = buf;
		if (ioctl(fd, OP_MODULE_BASE, &mb) != 0) {
			return 0;
		}
		return mb.基址头;
	}

	uintptr_t 获取基址Bss(char* name) {
		if (isProject2DriverValue(Drivermodel)) {
            if (backend_driver_value == 7)
                return twt_driver_v2 ? twt_driver_v2->get_module_bss(name) : 0;
            if (backend_driver_value == 8 || backend_driver_value == 9 || backend_driver_value == 11)
                return linyu_driver ? linyu_driver->Get_ModuleBaseBss(name) : 0;
            return 0;
        }
		if (Drivermodel == 7 && twt_driver)
		{
			return twt_driver->get_module_bss(name);
		}
		return 0;
	}

	void hide_process() { ioctl(fd, OP_HIDE_PROCESS); }

	void hide_pid_process(unsigned int& pid) {
		ioctl(fd, OP_PID_HIDE_PROCESS, pid);
	}

	// clearOrangeCache / reinitOrangeKernel 已随 OrangeKernel.a 一并移除

	Paradise_hook_driver* get_paradise_driver() {
		return (Drivermodel == 8) ? paradise_driver : nullptr;
	}

};

long int get_module_base1(int pid, const char* module_name)
{

	FILE* fp;
	long addr = 0;
	char* pch;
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

static c_driver* 驱动 = nullptr;

void createDriverInstance() {
    if (!驱动) {
        驱动 = new c_driver();
        printf("驱动实例创建完成\n");
    }
}

int getPID(char* PackageName)
{
	FILE* fp;
    char cmd[0x100] = "pidof ";
    strcat(cmd, PackageName);
    fp = popen(cmd,"r");
    fscanf(fp,"%d", &进程);
    pclose(fp);
	if (进程 > 0)
	{

	    createDriverInstance();
		驱动->初始化(进程);
	}
    return 进程;
}
long getModuleBase(int pid, const char* module_name)
{
	long addr = 0;
	char module[64], lj[64], buff[256];
	char* part;
	bool bss = false;
	strcpy(module, module_name);
	part = strtok(module, ":");
	strcpy(module, part);
	part = strtok(NULL, ":");
	if (part)
	{
		if (strcmp(part, "bss") == 0)
			bss = true;
	}
	if (pid <= 0)
		snprintf(lj, sizeof(lj), "/proc/self/maps");
	else
		snprintf(lj, sizeof(lj), "/proc/%d/maps", pid);
	FILE* fp = fopen(lj, "r");
	if (fp)
	{
		while (fgets(buff, sizeof(buff), fp))
		{
			if (strstr(buff, module) != NULL)
			{
				if (strstr(buff, ".so") != NULL)
				{
					long add;
					sscanf(buff, "%lx-%*lx", &add);
					fgets(buff, sizeof(buff), fp);
					if (strstr(buff, module) == NULL) {
						fgets(buff, sizeof(buff), fp);
					}
					if (strstr(buff, module) != NULL)
					{
						if (bss) {
							while (fgets(buff, sizeof(buff), fp))
							{
								if (strstr(buff, "[anon:.bss]") != NULL)
								{
									sscanf(buff, "%lx-%*lx", &addr);
									break;
								}
							}
							break;
						}
						else {
							addr = add;
							break;
						}
					}
				}
				else {
					sscanf(buff, "%lx-%*lx", &addr);
					break;
				}
			}
		}
		fclose(fp);
	}
	return addr;
}

long ReadValue(long addr)
{
	long he=0;
	if (addr < 0xFFFFFFFF){
		驱动->读取(addr, &he, 4);
	}else{
		驱动->读取(addr, &he, 8);
		he=he&0xFFFFFFFFFFFF;
	}
	return he;
}

long ReadDword(long addr)
{
	long he=0;
	驱动->读取(addr, &he, 4);
	return he;
}

struct Vector2A {
	float X;
	float Y;

	Vector2A() {
		this->X = 0;
		this->Y = 0;
	}

	Vector2A(float x, float y) {
		this->X = x;
		this->Y = y;
	}
};

struct Vector3A {
	float X;
	float Y;
	float Z;

	Vector3A() {
		this->X = 0;
		this->Y = 0;
		this->Z = 0;
	}

	Vector3A(float x, float y, float z) {
		this->X = x;
		this->Y = y;
		this->Z = z;
	}

};

bool initializeDriverSystem() {

    createDriverInstance();

    if (驱动) {
        return 驱动->initializeDriver();
    } else {
        printf("错误：驱动实例创建失败\n");
        return false;
    }
}

bool Kernel_v()
{
    printf("[橘子6.0] 开始自动内核版本检测...\n");

    if (!runtime_paths::EnsureRuntimeDirectories()) {
        printf("[-] 运行时目录创建失败\n");
        return false;
    }

    const std::string orange_path = runtime_paths::OrangeDir();
    const std::string orange_sh_path =
        runtime_paths::Join(orange_path, "Orange.sh");

    struct stat st;
    if (stat(orange_path.c_str(), &st) != 0 || !S_ISDIR(st.st_mode)) {

        return false;
    }

    if (stat(orange_sh_path.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) {

        return false;
    }

    printf("[+] 检测到Orange文件夹和脚本\n");

    const char* kernel_command = "uname -r";
    FILE* file = popen(kernel_command, "r");
    if (file == NULL) {

        return false;
    }

    char kernel_version[256];
    if (fgets(kernel_version, sizeof(kernel_version), file) == NULL) {
        pclose(file);

        return false;
    }
    pclose(file);

    kernel_version[strcspn(kernel_version, "\n")] = 0;

    int major, minor, patch;
    if (sscanf(kernel_version, "%d.%d.%d", &major, &minor, &patch) < 2) {

        return false;
    }

    int kernel_series = 0;
    int version_choice = 0;

    if (major == 4) {
        kernel_series = 1;

        if (minor == 9) {
            version_choice = 1;
        } else if (minor == 14) {
            if (patch >= 180) {
                version_choice = 2;
            } else if (patch >= 141) {
                version_choice = 3;
            } else {
                version_choice = 4;
            }
        } else if (minor == 19) {
            version_choice = 8;
        } else {
            version_choice = 1;
        }
    } else if (major == 5) {
        kernel_series = 2;
        if (minor == 4) {
            version_choice = 3;
        } else if (minor == 10) {
            version_choice = 1;
        } else if (minor == 15) {
            version_choice = 2;
        } else {
            version_choice = 1;
        }
    } else if (major == 6) {
        kernel_series = 3;
        if (minor == 1) {
            version_choice = 1;
        } else if (minor == 6) {
            version_choice = 2;
        } else {
            version_choice = 1;
        }
    } else {
        printf("[-] 不支持的内核版本: %d.%d.%d\n", major, minor, patch);
        return false;
    }

    if (access(orange_sh_path.c_str(), X_OK) != 0) {

        char chmod_cmd[1024];
        snprintf(chmod_cmd, sizeof(chmod_cmd), "chmod +x '%s'",
                 orange_sh_path.c_str());
        system(chmod_cmd);
    }

    char command1[1024];
    snprintf(command1, sizeof(command1),
        "cd '%s' && echo -e '%d\\n%d\\n' | sh Orange.sh 2>&1",
        orange_path.c_str(), kernel_series, version_choice);

    int result1 = system(command1);

    if (result1 == 0) {

        return true;
    }

    char command2[1024];
    snprintf(command2, sizeof(command2),
        "cd '%s' && echo -e '%d\\n%d\\n' | ./Orange.sh 2>&1",
        orange_path.c_str(), kernel_series, version_choice);

    int result2 = system(command2);

    if (result2 == 0) {

        return true;
    }

    if (access("/system/bin/bash", F_OK) == 0) {
        char command3[1024];
        snprintf(command3, sizeof(command3),
            "cd '%s' && echo -e '%d\\n%d\\n' | /system/bin/bash Orange.sh 2>&1",
            orange_path.c_str(), kernel_series, version_choice);

        int result3 = system(command3);

        if (result3 == 0) {

            return true;
        }
    }

    return false;
}

typedef uint16_t UTF16;

typedef uint8_t UTF8;

void getUTF8(UTF8 *buf, unsigned long namepy)
{
    UTF16 buf16[16] = {0};
    驱动->读取(namepy, buf16, 28);

    UTF16 *pTempUTF16 = buf16;
    UTF8 *pTempUTF8 = buf;
    UTF8 *pUTF8End = pTempUTF8 + 32;

    while (pTempUTF16 < buf16 + 14)
    {
        if (*pTempUTF16 <= 0x007F && pTempUTF8 + 1 < pUTF8End)
        {
            *pTempUTF8++ = (UTF8)*pTempUTF16;
        }
        else if (*pTempUTF16 >= 0x0080 && *pTempUTF16 <= 0x07FF && pTempUTF8 + 2 < pUTF8End)
        {
            *pTempUTF8++ = (*pTempUTF16 >> 6) | 0xC0;
            *pTempUTF8++ = (*pTempUTF16 & 0x3F) | 0x80;
        }
        else if (*pTempUTF16 >= 0x0800 && *pTempUTF16 <= 0xFFFF && pTempUTF8 + 3 < pUTF8End)
        {
            *pTempUTF8++ = (*pTempUTF16 >> 12) | 0xE0;
            *pTempUTF8++ = ((*pTempUTF16 >> 6) & 0x3F) | 0x80;
            *pTempUTF8++ = (*pTempUTF16 & 0x3F) | 0x80;
        }
        else
        {
            break;
        }
        pTempUTF16++;
    }
    *pTempUTF8 = 0;
}

void addPrefixAndRewriteUTF8(unsigned long namepy_addr)
{

    UTF8 originalBuf[32] = {0};
    getUTF8(originalBuf, namepy_addr);

    UTF8 prefix[] = {0xEF, 0xBC, 0xBB, 0xE4, 0xBA, 0xBA, 0xE6, 0x9C, 0xBA, 0xEF, 0xBC, 0xBD, 0};

    int prefixLen = 12;
    int originalLen = 0;
    while (originalLen < 31 && originalBuf[originalLen] != 0) {
        originalLen++;
    }

    UTF8 newBuf[32] = {0};

    for (int i = 0; i < prefixLen && i < 31; i++) {
        newBuf[i] = prefix[i];
    }

    int copyLen = (originalLen > 31 - prefixLen) ? (31 - prefixLen) : originalLen;
    for (int i = 0; i < copyLen; i++) {
        newBuf[prefixLen + i] = originalBuf[i];
    }

    UTF16 utf16Buf[16] = {0};
    UTF8 *pTempUTF8 = newBuf;
    UTF16 *pTempUTF16 = utf16Buf;

    while (*pTempUTF8 && pTempUTF16 < utf16Buf + 14) {
        if ((*pTempUTF8 & 0x80) == 0) {

            *pTempUTF16++ = *pTempUTF8++;
        } else if ((*pTempUTF8 & 0xE0) == 0xC0) {

            if ((pTempUTF8[1] & 0xC0) == 0x80) {
                *pTempUTF16++ = ((pTempUTF8[0] & 0x1F) << 6) | (pTempUTF8[1] & 0x3F);
                pTempUTF8 += 2;
            }
        } else if ((*pTempUTF8 & 0xF0) == 0xE0) {

            if ((pTempUTF8[1] & 0xC0) == 0x80 && (pTempUTF8[2] & 0xC0) == 0x80) {
                *pTempUTF16++ = ((pTempUTF8[0] & 0x0F) << 12) | ((pTempUTF8[1] & 0x3F) << 6) | (pTempUTF8[2] & 0x3F);
                pTempUTF8 += 3;
            }
        } else {
            break;
        }
    }

    驱动->写入(namepy_addr, utf16Buf, 28);

    printf("修改完成！\n");
}

void setUTF8NameWithType(unsigned long namepy_addr, unsigned long nameLenAddr, bool isBot ,int StartGame)
{
	if (StartGame == 0)
	{

		return;
	}

    UTF8 originalBuf[32] = {0};
    getUTF8(originalBuf, namepy_addr);

    if (strncmp((char*)originalBuf, "[人机]", strlen("[人机]")) == 0 ||
        strncmp((char*)originalBuf, "[真人]", strlen("[真人]")) == 0)
    {
        return;
    }

    const char *prefix = isBot ? "[人机]" : "[真人]";

    UTF8 combined[64] = {0};
    snprintf((char *)combined, sizeof(combined), "%s%s", prefix, (char *)originalBuf);

    UTF8 newBuf[32] = {0};
    int i = 0;
    while (i < 31 && combined[i] != 0) {
        newBuf[i] = combined[i];
        i++;
    }
    newBuf[i] = 0;

    UTF16 utf16Buf[16] = {0};
    UTF8  *pTempUTF8  = newBuf;
    UTF16 *pTempUTF16 = utf16Buf;

    while (*pTempUTF8 && pTempUTF16 < utf16Buf + 14) {
        if ((*pTempUTF8 & 0x80) == 0) {

            *pTempUTF16++ = *pTempUTF8++;
        } else if ((*pTempUTF8 & 0xE0) == 0xC0) {

            if ((pTempUTF8[1] & 0xC0) == 0x80) {
                *pTempUTF16++ = ((pTempUTF8[0] & 0x1F) << 6) | (pTempUTF8[1] & 0x3F);
                pTempUTF8 += 2;
            } else {
                break;
            }
        } else if ((*pTempUTF8 & 0xF0) == 0xE0) {

            if ((pTempUTF8[1] & 0xC0) == 0x80 && (pTempUTF8[2] & 0xC0) == 0x80) {
                *pTempUTF16++ = ((pTempUTF8[0] & 0x0F) << 12) |
                                 ((pTempUTF8[1] & 0x3F) << 6)  |
                                  (pTempUTF8[2] & 0x3F);
                pTempUTF8 += 3;
            } else {
                break;
            }
        } else {

            break;
        }
    }

                int currentValue = 驱动->读取整数(nameLenAddr);
                驱动->写入<int>(nameLenAddr, currentValue + 4);

    驱动->写入(namepy_addr, utf16Buf, 28);

}

void restoreUTF8Name(unsigned long namepy_addr, unsigned long nameLenAddr)
{

    UTF8 currentBuf[32] = {0};
    getUTF8(currentBuf, namepy_addr);

    const char *prefixBot   = "[人机]";
    const char *prefixHuman = "[真人]";
    int removeBytes = 0;

    if (strncmp((char*)currentBuf, prefixBot, strlen(prefixBot)) == 0 ||
        strncmp((char*)currentBuf, prefixHuman, strlen(prefixHuman)) == 0)
    {

        removeBytes = strlen(prefixBot);
    }
    else
    {

        return;
    }

    UTF8 restoredUTF8[32] = {0};
    int writeIdx = 0;
    for (int readIdx = removeBytes; readIdx < 31 && currentBuf[readIdx] != 0; ++readIdx)
    {
        restoredUTF8[writeIdx++] = currentBuf[readIdx];
    }
    restoredUTF8[writeIdx] = 0;

    UTF16 utf16Buf[16] = {0};
    UTF8  *pTempUTF8  = restoredUTF8;
    UTF16 *pTempUTF16 = utf16Buf;

    while (*pTempUTF8 && pTempUTF16 < utf16Buf + 14)
    {
        if ((*pTempUTF8 & 0x80) == 0)
        {

            *pTempUTF16++ = *pTempUTF8++;
        }
        else if ((*pTempUTF8 & 0xE0) == 0xC0)
        {

            if ((pTempUTF8[1] & 0xC0) == 0x80)
            {
                *pTempUTF16++ = ((pTempUTF8[0] & 0x1F) << 6) | (pTempUTF8[1] & 0x3F);
                pTempUTF8 += 2;
            }
            else
            {
                break;
            }
        }
        else if ((*pTempUTF8 & 0xF0) == 0xE0)
        {

            if ((pTempUTF8[1] & 0xC0) == 0x80 && (pTempUTF8[2] & 0xC0) == 0x80)
            {
                *pTempUTF16++ = ((pTempUTF8[0] & 0x0F) << 12) |
                                 ((pTempUTF8[1] & 0x3F) << 6)  |
                                  (pTempUTF8[2] & 0x3F);
                pTempUTF8 += 3;
            }
            else
            {
                break;
            }
        }
        else
        {

            break;
        }
    }

    驱动->写入(namepy_addr, utf16Buf, 28);
}

// 已移除: ReadFunc.h 是 OrangeKernel 类的模板方法实现, 跟 OrangeKernel.a 一起退役。
// #include "ReadFunc.h"

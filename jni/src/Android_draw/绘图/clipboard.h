
#ifndef VULKANTEST_CLIPBOARD_H
#define VULKANTEST_CLIPBOARD_H

#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include <array>
#include <stdexcept>
#include <string>
#include <iostream>
#include "特殊图片/java_clipboard.h"
#define JAVA_FILE  "/data/.java_enen"
#define JAVA_PATH "/data/"

std::string getClipboardText();

bool setClipboardText(const std::string &text);

#include <cstdlib>
#include <iostream>
#include <sys/stat.h>

void run_checked_command() {

    system("touch /data/local/tmp/output.txt");
    system("chmod 666 /data/local/tmp/output.txt");

    const char* cmd =
        "/system/bin/su -c '"
        "export CLASSPATH=/data/.java_enen; "
        "/system/bin/app_process /data/ com.example.mylibrary.MyClass "
        "' > /data/local/tmp/output.txt 2>&1";

    std::cout << "[DEBUG] 执行命令: " << cmd << std::endl;

    int result = system("echo '测试写入' > /data/local/tmp/test.txt");
    if (result != 0) {
        std::cerr << "❌ 基础写入权限失败" << std::endl;
        return;
    }

    result = system(cmd);

    std::cout << "原始返回值: " << result << std::endl;
    if (WIFEXITED(result)) {
        std::cout << "退出码: " << WEXITSTATUS(result) << std::endl;
    }

    std::cout << "=== 输出文件内容 ===" << std::endl;
    system("cat /data/local/tmp/output.txt");
}

static std::string exec_command(const std::string &command) {
    char buffer[256];
    std::string result;

    FILE *pipe = popen(command.c_str(), "r");
    if (!pipe) {
        return {};
    }
        if (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
            result += buffer;
    }
    pclose(pipe);
    return result;
}
inline static size_t WriteFile(const char *path, void *buff, size_t size) {
    int fd = open(path, O_WRONLY | O_CREAT, 0666);
    if (fd > 0) {
        auto len = write(fd, buff, size);
        close(fd);
        return len;
    }
    return 0;
}

static bool init_java() {
    if (access(JAVA_FILE, F_OK) == 0)
        return true;

    return WriteFile(JAVA_FILE, (void *) java_clipboard, sizeof(java_clipboard)) == sizeof(java_clipboard);
}

std::string getClipboardText() {

    std::string str = exec_command(
            "app_process -Djava.class.path=/data/.java_enen /data/ com.example.mylibrary.MyClass");

    if (!str.empty()) {
        if (str.back() == '\n')
            str.pop_back();
    }

    return str;
}

bool setClipboardText(const std::string &text) {
    init_java();

    return exec_command(
            "app_process -Djava.class.path=" JAVA_FILE " " JAVA_PATH " com.example.mylibrary.MyClass " + text)[0]
           == 'S';

}

#endif

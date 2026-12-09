#include <android/log.h>

#define TAG "Moon-Mem"
#define LOGD(...) __android_log_print(ANDROID_LOG_DEBUG, TAG, __VA_ARGS__)
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)
#define LOGF(...) __android_log_print(ANDROID_LOG_FATAL, TAG, __VA_ARGS__)

#define LOG(fmt, ...)                                                                                           \
    LOGI("[%s] " fmt "\n", __func__, ##__VA_ARGS__)

#define ERROR_LOG(fmt, ...)                                                                                     \
  do {                                                                                                          \
    LOGE("[!] [%s:%d:%s]: \n", __FILE__, __LINE__, __func__);                                                   \
    LOGE("[!] " fmt "\n", ##__VA_ARGS__);                                                                       \
  } while (0)

// time_driver.a 是按 Android API 23+ 编译的，目标工程仍保持 API 22。
// API 22 的 bionic 通过 __sF 数组提供 stderr，而新库直接引用 stderr 符号；
// 这里提供一个弱兼容符号，避免降低项目原有的最低 API 版本。
#include <stdio.h>

#if defined(__ANDROID__) && __ANDROID_API__ < 23
#undef stderr
extern "C" FILE* stderr __attribute__((weak, visibility("default"))) = &__sF[2];
#endif

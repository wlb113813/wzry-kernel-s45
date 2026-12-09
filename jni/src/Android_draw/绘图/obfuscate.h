#pragma once
#ifndef OBFUSCATE_H
#define OBFUSCATE_H

#include <cstdint>
#include <cstddef>
#include <utility>
#include <string>
#include <vector>
#include <type_traits>

#define ENABLE_OBFUSCATION 1

#if ENABLE_OBFUSCATION

#ifdef __cplusplus
static constexpr int CTime = __TIME__[0]*7 + __TIME__[1]*13 + __TIME__[3]*17 + __TIME__[4]*23 + __TIME__[6]*29 + __TIME__[7]*31;
#define RND_SEED(i) ((__COUNTER__ + CTime + __LINE__ + i) * 2654435761u)
#else
#error "obfuscate.h: 本头文件需要C++环境支持。"
#endif
#define INLINE inline __attribute__((always_inline))
#define NOINLINE __attribute__((noinline))

#if (defined(__aarch64__) || defined(_M_ARM64))
INLINE uint64_t get_cpu_ticks() {
    uint64_t t;
    asm volatile("mrs %0, cntvct_el0":"=r"(t));
    return t;
}
#endif

namespace protector {
    namespace phantom {

        template<typename T>
        INLINE T deobfuscate_num(const T value, const T key1, const T key2) {
            volatile T v = value; volatile T k1 = key1; volatile T k2 = key2;
            return (v ^ k1) ^ k2;
        }

        #if (defined(__aarch64__) || defined(_M_ARM64))

        INLINE uint32_t calculate_checksum(const void* data, size_t size) {
            if (!data || size == 0) return 0;
            uint32_t checksum = 0;
            const uint8_t* p = (const uint8_t*)data;
            for (size_t i = 0; i < size; ++i) {
                checksum = (checksum >> 5) | (checksum << 27);
                checksum += p[i] + RND_SEED(i);
            }
            return checksum;
        }

        struct secure_call_info { uintptr_t encrypted_ptr; uint64_t static_key; uint32_t checksum; };
        inline std::vector<secure_call_info>& get_function_table() { static std::vector<secure_call_info> table; return table; }
        struct function_registrar {
            function_registrar(void* func_ptr, size_t id) {
                if (id >= get_function_table().size()) { get_function_table().resize(id + 1); }
                uint64_t key = RND_SEED(id);
                get_function_table()[id] = {(uintptr_t)func_ptr ^ key, key, 0};
            }
        };

        template<size_t ID_TO_CALL>
        INLINE uintptr_t dispatcher_full_protection() {
            volatile uint64_t start_ticks = get_cpu_ticks();
            auto& info_to_call = get_function_table()[ID_TO_CALL];
            uintptr_t original_ptr = info_to_call.encrypted_ptr ^ info_to_call.static_key;

            if (info_to_call.checksum == 0) {
                info_to_call.checksum = calculate_checksum((void*)original_ptr, 32);
            } else {
                if (calculate_checksum((void*)original_ptr, 32) != info_to_call.checksum) {
                    volatile int* p = nullptr; *p = 0;
                }
            }

            volatile uint64_t dynamic_key = get_cpu_ticks();
            uintptr_t decrypted_ptr = (info_to_call.encrypted_ptr ^ info_to_call.static_key) ^ dynamic_key ^ dynamic_key;

            if ((get_cpu_ticks() - start_ticks) > 1000000) { volatile int* p = nullptr; *p = 0; }
            return decrypted_ptr;
        }

        template<size_t ID_TO_CALL>
        INLINE uintptr_t dispatcher_fast() {

            const auto& info_to_call = get_function_table()[ID_TO_CALL];
            volatile uint64_t dynamic_key = get_cpu_ticks();
            uintptr_t decrypted_ptr = (info_to_call.encrypted_ptr ^ info_to_call.static_key) ^ dynamic_key ^ dynamic_key;
            return decrypted_ptr;
        }
        #endif

        using size_type = std::size_t; using key_type = std::uint64_t;
        constexpr key_type generate_key(key_type s) { s^=(s>>33); s*=0xff51afd7ed558ccdull; s^=(s>>33); s*=0xc4ceb9fe1a85ec53ull; s^=(s>>33); s|=0x0101010101010101ull; return s; }
        template<key_type K>constexpr void enc(char* d,size_t s){for(size_t i=0;i<s;++i){d[i]+=i;d[i]^=(K>>((i%8)*8));}}
        template<key_type K>INLINE void dec(char* d,size_t s){for(size_t i=0;i<s;++i){d[i]^=(K>>((i%8)*8));d[i]-=i;}}
        template<key_type K>INLINE void renc(char* d,size_t s){for(size_t i=0;i<s;++i){d[i]+=i;d[i]^=(K>>((i%8)*8));}}
        template<size_t N,key_type K>class obfuscator{char d[N]{};public:constexpr obfuscator(const char* s){for(size_t i=0;i<N;++i)d[i]=s[i];enc<K>(d,N);}constexpr const char*get()const{return d;}};
        template<typename M>class scoped_decrypter;
        template<size_t N,key_type K>class manager{char d[N];friend class scoped_decrypter<manager<N,K>>;void decrypt(){dec<K>(d,N);}void reencrypt(){renc<K>(d,N);}public:INLINE manager(const obfuscator<N,K>& o){for(size_t i=0;i<N;++i)d[i]=o.get()[i];}~manager(){for(size_t i=0;i<N;++i)d[i]=0;}char*get(){return d;}};
        template<typename M>class scoped_decrypter{M& m;char*p;public:INLINE explicit scoped_decrypter(M& m_):m(m_){m.decrypt();p=m.get();}INLINE ~scoped_decrypter(){m.reencrypt();}INLINE operator const char*()const{return p;}INLINE operator std::string()const{return std::string(p);}};
    }
}

#define OBF_STR(str) \
    [&]() { \
        constexpr uint64_t key = protector::phantom::generate_key(RND_SEED(0)); \
        constexpr auto obfuscator = protector::phantom::obfuscator<sizeof(str), key>(str); \
        thread_local static auto manager_instance = protector::phantom::manager<sizeof(str), key>(obfuscator); \
        return protector::phantom::scoped_decrypter<decltype(manager_instance)>(manager_instance); \
    }()

#define OBF_NUM(num) \
    []() { \
        using num_type = decltype(num); \
        constexpr num_type key1 = (num_type)(RND_SEED(1)); \
        constexpr num_type key2 = (num_type)(RND_SEED(2)); \
        constexpr num_type encrypted_val = (num_type)(num) ^ key1 ^ key2; \
        return protector::phantom::deobfuscate_num(encrypted_val, key1, key2); \
    }()

#if (defined(__aarch64__) || defined(_M_ARM64))

#define CALL(func, ...) \
    [&]() { \
        constexpr size_t vmp_id = __COUNTER__; \
        static protector::phantom::function_registrar registrar((void*)&func, vmp_id); \
        uintptr_t target_addr = protector::phantom::dispatcher_full_protection<vmp_id>(); \
        auto to_call = (decltype(&func))target_addr; \
        return to_call(__VA_ARGS__); \
    }()

#define FAST_CALL(func, ...) \
    [&]() { \
        constexpr size_t vmp_id = __COUNTER__; \
        static protector::phantom::function_registrar registrar((void*)&func, vmp_id); \
        uintptr_t target_addr = protector::phantom::dispatcher_fast<vmp_id>(); \
        auto to_call = (decltype(&func))target_addr; \
        return to_call(__VA_ARGS__); \
    }()

#else
#define CALL(func, ...) (func(__VA_ARGS__))
#define FAST_CALL(func, ...) (func(__VA_ARGS__))
#endif

#else

#define OBF_STR(str) str
#define OBF_NUM(num) num
#define CALL(func, ...) (func(__VA_ARGS__))
#define FAST_CALL(func, ...) (func(__VA_ARGS__))

#endif

#ifndef AY_OBFUSCATE_H
#define AY_OBFUSCATE_H

#ifdef _MSC_VER
#define AY_CAT(X,Y) AY_CAT2(X,Y)
#define AY_CAT2(X,Y) X##Y
#define AY_LINE int(AY_CAT(__LINE__,U))
#else
#define AY_LINE __LINE__
#endif

#ifndef AY_OBFUSCATE_DEFAULT_KEY
#define AY_OBFUSCATE_DEFAULT_KEY ay::generate_key(AY_LINE)
#endif

namespace ay {
    using size_type = unsigned long long;
    using key_type = unsigned long long;

    constexpr key_type generate_key(key_type seed) {
        key_type key = seed;
        key ^= (key >> 33); key *= 0xff51afd7ed558ccdull;
        key ^= (key >> 33); key *= 0xc4ceb9fe1a85ec53ull;
        key ^= (key >> 33); key |= 0x0101010101010101ull;
        return key;
    }

    constexpr void cipher(char* data, size_type size, key_type key) {
        for (size_type i = 0; i < size; i++)
            data[i] ^= char(key >> ((i % 8) * 8));
    }

    template <size_type N, key_type KEY>
    class obfuscator {
    public:
        constexpr obfuscator(const char* data) {
            for (size_type i = 0; i < N; i++) m_data[i] = data[i];
            cipher(m_data, N, KEY);
        }
        constexpr const char* data() const { return &m_data[0]; }
        constexpr size_type size() const { return N; }
        constexpr key_type key() const { return KEY; }
    private:
        char m_data[N]{};
    };

    template <size_type N, key_type KEY>
    class obfuscated_data {
    public:
        obfuscated_data(const obfuscator<N, KEY>& obf) {
            for (size_type i = 0; i < N; i++) m_data[i] = obf.data()[i];
        }
        ~obfuscated_data() { for (size_type i = 0; i < N; i++) m_data[i] = 0; }
        operator char* () { decrypt(); return m_data; }
        void decrypt() { if (m_encrypted) { cipher(m_data, N, KEY); m_encrypted = false; } }
        void encrypt() { if (!m_encrypted) { cipher(m_data, N, KEY); m_encrypted = true; } }
        bool is_encrypted() const { return m_encrypted; }
    private:
        char m_data[N];
        bool m_encrypted{ true };
    };

    template <size_type N, key_type KEY = AY_OBFUSCATE_DEFAULT_KEY>
    constexpr auto make_obfuscator(const char(&data)[N]) {
        return obfuscator<N, KEY>(data);
    }
}

#define AY_OBFUSCATE(data) AY_OBFUSCATE_KEY(data, AY_OBFUSCATE_DEFAULT_KEY)

#define AY_OBFUSCATE_KEY(data, key) \
    []() -> ay::obfuscated_data<sizeof(data)/sizeof(data[0]), key>& { \
        static_assert(sizeof(decltype(key)) == sizeof(ay::key_type), "key must be a 64 bit unsigned integer"); \
        static_assert((key) >= (1ull << 56), "key must span all 8 bytes"); \
        constexpr auto n = sizeof(data)/sizeof(data[0]); \
        constexpr auto obfuscator = ay::make_obfuscator<n, key>(data); \
        thread_local auto obfuscated_data = ay::obfuscated_data<n, key>(obfuscator); \
        return obfuscated_data; \
    }()

#endif

#endif

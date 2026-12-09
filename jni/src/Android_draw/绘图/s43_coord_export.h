
#ifndef S43_COORD_EXPORT_H_
#define S43_COORD_EXPORT_H_

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>

namespace S43Export {

static const char     kPath[]       = "/data/local/tmp/s43_coords.bin";
static const uint32_t kMagic        = 0x43333453u;
static const uint32_t kVersion      = 1u;
static const int      kMaxActors    = 16;

#pragma pack(push, 1)
struct Header {
    uint32_t magic;
    uint32_t version;
    volatile uint64_t seq;
    uint64_t frame_seq;
    uint64_t timestamp_ms;
    uint32_t actor_count;
    uint32_t encrypted_mask;
    int32_t  self_x;
    int32_t  self_y;
    uint64_t self_actor;
    uint32_t game_state;
    uint32_t pid;
    uint64_t reserved[2];
};

struct Actor {
    uint64_t actor_addr;
    int32_t  player_id;
    int32_t  camp;
    int32_t  hero_id;
    int32_t  x;
    int32_t  y;
    int32_t  hp;
    uint8_t  enemy;
    uint8_t  encrypted;
    uint8_t  visible;
    uint8_t  alive;
    int32_t  speed;
    int32_t  reserved2;
};
#pragma pack(pop)

static const uint32_t kShmSize =
    (uint32_t)(sizeof(Header) + sizeof(Actor) * kMaxActors);

struct State {
    int      fd;
    uint8_t* shm;
    Header*  hdr;
    Actor*   body;

    Actor    staging[kMaxActors];
    uint32_t staging_count;
    uint32_t staging_encrypted_mask;
    uint64_t frame_seq;
};

inline State& GetState() {
    static State s = {-1, nullptr, nullptr, nullptr,
                      {}, 0, 0, 0};
    return s;
}

inline bool EnsureInit() {
    State& s = GetState();
    if (s.shm) return true;

    int fd = open(kPath, O_RDWR | O_CREAT, 0644);
    if (fd < 0) {
        return false;
    }
    if (ftruncate(fd, kShmSize) != 0) {
        close(fd);
        return false;
    }
    void* p = mmap(nullptr, kShmSize, PROT_READ | PROT_WRITE,
                   MAP_SHARED, fd, 0);
    if (p == MAP_FAILED) {
        close(fd);
        return false;
    }

    s.fd   = fd;
    s.shm  = static_cast<uint8_t*>(p);
    s.hdr  = reinterpret_cast<Header*>(s.shm);
    s.body = reinterpret_cast<Actor*>(s.shm + sizeof(Header));

    s.hdr->magic       = kMagic;
    s.hdr->version     = kVersion;
    s.hdr->seq         = 0;
    s.hdr->frame_seq   = 0;
    s.hdr->actor_count = 0;
    s.hdr->encrypted_mask = 0;
    s.hdr->pid         = (uint32_t)getpid();
    return true;
}

inline uint64_t MonoMillis() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
}

inline void FrameBegin() {
    if (!EnsureInit()) return;
    State& s = GetState();
    s.staging_count          = 0;
    s.staging_encrypted_mask = 0;
    s.frame_seq             += 1;
}

inline void PushActor(int idx,
                      uint64_t actor_addr,
                      int32_t  player_id,
                      int32_t  camp,
                      int32_t  hero_id,
                      int32_t  x,
                      int32_t  y,
                      int32_t  hp,
                      bool     enemy,
                      bool     encrypted,
                      uint8_t  visible,
                      bool     alive,
                      int32_t  speed = 0) {
    if (idx < 0 || idx >= kMaxActors) return;
    State& s = GetState();
    if (!s.shm) return;

    Actor& a = s.staging[idx];
    a.actor_addr = actor_addr;
    a.player_id  = player_id;
    a.camp       = camp;
    a.hero_id    = hero_id;
    a.x          = x;
    a.y          = y;
    a.hp         = hp;
    a.enemy      = enemy ? 1 : 0;
    a.encrypted  = encrypted ? 1 : 0;
    a.visible    = visible;
    a.alive      = alive ? 1 : 0;
    a.speed      = speed;
    a.reserved2  = 0;

    if ((uint32_t)idx + 1 > s.staging_count) {
        s.staging_count = (uint32_t)idx + 1;
    }
    if (encrypted) {
        s.staging_encrypted_mask |= (1u << idx);
    }
}

inline void FrameCommit(int32_t  self_x,
                        int32_t  self_y,
                        uint64_t self_actor,
                        uint32_t game_state = 0) {
    State& s = GetState();
    if (!s.shm) return;

    uint64_t cur = s.hdr->seq;
    s.hdr->seq = cur + 1;
    __sync_synchronize();

    s.hdr->frame_seq      = s.frame_seq;
    s.hdr->timestamp_ms   = MonoMillis();
    s.hdr->actor_count    = s.staging_count;
    s.hdr->encrypted_mask = s.staging_encrypted_mask;
    s.hdr->self_x         = self_x;
    s.hdr->self_y         = self_y;
    s.hdr->self_actor     = self_actor;
    s.hdr->game_state     = game_state;
    s.hdr->pid            = (uint32_t)getpid();

    if (s.staging_count > 0) {
        memcpy(s.body, s.staging, sizeof(Actor) * s.staging_count);
    }

    __sync_synchronize();

    s.hdr->seq = cur + 2;
}

}

#endif

#ifndef PAL_MONITOR_CALL_H_
#define PAL_MONITOR_CALL_H_
#include <stdint.h>
#include "pal.h"

struct monitor_call_data {
    uint64_t rax;
    uint64_t rbx;
    uint64_t rcx;
    uint64_t rdx;
    uint64_t r8;
    uint64_t r9;
};

void monitor_call(struct monitor_call_data* data);
void extended_monitor_call(struct monitor_call_data* data);
void pal_svsm_fail(const char* err, int errno);
void pal_svsm_exit(int exitcode);
void pal_svsm_debug_putc(char c);

int pal_svsm_free(void* addr, uint64_t size);
int pal_svsm_virt_alloc(void* addr, uint64_t size, pal_prot_flags_t prot);
int pal_svsm_mprotect(void* addr, uint64_t size, pal_prot_flags_t prot);
void* pal_svsm_mmap(void* addr, size_t size, int prot, int flags, int fd, size_t offset);
int pal_svsm_set_tcb(PAL_TCB* tcb);

/* ========== [MPK-DEV] MPK 六接口 - 开始 ========== */

/*
 * 接口1: 仅分配 pkey（不分配内存）
 * 调用号: 0x4FFFFFF1
 * 返回: 成功返回 pkey (1-15), 失败返回负数错误码 (-6=无空闲pkey)
 */
int pal_svsm_mpk_pkey_alloc(void);

/*
 * 接口2: 分配带 pkey 标记的内存
 * 调用号: 0x4FFFFFF3
 * 寄存器: rbx=addr, rcx=size, rdx=pkey
 * 参数:
 *   addr - 虚拟地址 (必须页对齐)
 *   size - 分配大小 (字节, 必须页对齐)
 *   pkey - 由 pkey_alloc 分配的 pkey (1-15)
 * 返回: 0=成功, 非0=错误码 (1=未对齐, 3=地址已用)
 */
int pal_svsm_mpk_alloc(void* addr, uint64_t size, uint32_t pkey);

/*
 * 接口3: 进入安全域（打开 PKRU 中 pkey 的读写权限）
 * 调用号: 0x4FFFFFF0
 * 寄存器: rbx=pkey
 * 参数:
 *   pkey - 要打开权限的 pkey (1-15)
 * 返回: 0=成功, 非0=错误码 (7=无效pkey, 8=安全策略拒绝)
 */
int pal_svsm_mpk_enter_domain(uint32_t pkey);

/*
 * 接口4: 退出安全域（关闭 PKRU 中 pkey 的权限）
 * 调用号: 0x4FFFFFEF
 * 寄存器: rbx=pkey
 * 参数:
 *   pkey - 要关闭权限的 pkey (1-15)
 * 返回: 0=成功, 非0=错误码 (7=无效pkey)
 */
int pal_svsm_mpk_exit_domain(uint32_t pkey);

/*
 * 接口5: 释放内存（仅释放内存，不释放 pkey）
 * 调用号: 0x4FFFFFF2
 * 寄存器: rbx=addr, rcx=size
 * 参数:
 *   addr - 虚拟地址 (必须与分配时相同)
 *   size - 释放大小 (必须与分配时相同)
 * 返回: 0=成功, 非0=错误码 (1=未对齐, 2=未找到, 4=大小不匹配)
 */
int pal_svsm_mpk_free(void* addr, uint64_t size);

/*
 * 接口6: 释放 pkey（可选同时释放内存）
 * 调用号: 0x4FFFFFEE
 * 寄存器: rbx=pkey, rcx=addr, rdx=size
 * 参数:
 *   pkey - 要释放的 pkey (1-15)
 *   addr - 虚拟地址 (0=不释放内存)
 *   size - 大小 (0=不释放内存)
 * 返回: 0=成功, 非0=错误码
 */
int pal_svsm_mpk_free_pkey(uint32_t pkey, void* addr, uint64_t size);

/*
 * 辅助: 查询当前 VMSA.pkru 值（调试/测试用）
 * 调用号: 0x4FFFFFED
 * 返回: 当前 PKRU 值 (uint32_t)
 */
uint32_t pal_svsm_mpk_query_pkru(void);

/* MPK 调试打印辅助函数 */
void pal_svsm_debug_print(const char* str);
void pal_svsm_debug_print_hex(uint64_t val);
void pal_svsm_debug_print_dec(int val);

/* ========== [MPK-DEV] MPK 六接口 - 结束 ========== */

typedef enum {
    PAL_SVSM_GUEST_REQUEST_FILEATTR=0,
    PAL_SVSM_GUEST_REQUEST_OPEN,
    PAL_SVSM_GUEST_REQUEST_READ,
} pal_svsm_guest_request_type_t;

struct pal_svsm_guest_request_arg {
    union {
        struct {
            char path[256];
            uint64_t size;
            uint32_t mode;
            int32_t ret;
        } fileattr;
        struct {
            char path[256];
            uint32_t fd;
        } open;
        struct {
            char buf[1024];
            uint64_t count;
            uint64_t offset;
            uint32_t fd;
        } read;
    };
};

int pal_svsm_guest_request(pal_svsm_guest_request_type_t type, void *arg, size_t size);

#endif // PAL_MONITOR_CALL_H_

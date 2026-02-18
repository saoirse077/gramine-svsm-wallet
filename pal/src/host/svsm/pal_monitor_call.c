#include "pal_monitor_call.h"
#include <string.h>
#define vc_injection "cpuid"

void monitor_call(struct monitor_call_data* data){

    __asm__ volatile(
        vc_injection
        : "+a" (data->rax), "+b" (data->rbx),
          "+c" (data->rcx), "+d" (data->rdx)
        );

}

void extended_monitor_call(struct monitor_call_data* data) {
    // Additional registers are used
    // This only affects the gramine side
    // since the Monitor receives the whole
    // VMSA regardless
    __asm__ volatile(
        "mov %4, %%r8\r\n"
        "mov %5, %%r9\r\n"
        vc_injection
        : "+a" (data->rax), "+b" (data->rbx),
          "+c" (data->rcx), "+d" (data->rdx)
        : "r" (data->r8), "r" (data->r9)
        : "r8", "r9"
        );

}

size_t max_string_length = 100;

//Forwards the errors in the pal to the monitor
void pal_svsm_fail(const char* err, int errno){
    struct monitor_call_data data;
    data.rax = 0x4FFFFFFF;
    data.rbx = (uint64_t)err;
    data.rcx = errno;
    data.rdx = 0;
    monitor_call(&data);
}

void pal_svsm_exit(int exitcode) {
    struct monitor_call_data data;
    data.rax = 0x4FFFFFFE;
    data.rbx = exitcode;
    monitor_call(&data);
}

void pal_svsm_debug_putc(char c){
    struct monitor_call_data data;
    data.rax = 0x4FFFFFFD;
    data.rbx = c;
    data.rcx = 0;
    monitor_call(&data);
}


int pal_svsm_virt_alloc(void* addr, uint64_t size, pal_prot_flags_t flags){
    struct monitor_call_data data;
    data.rax = 0x4FFFFFFC;
    data.rbx = (uint64_t)addr;
    data.rcx = size;
    data.rdx = flags;

    monitor_call(&data);

    return data.rcx;
}

int pal_svsm_free(void* addr, uint64_t size) {
    struct monitor_call_data data;
    data.rax = 0x4FFFFFF6;
    data.rbx = (uint64_t)addr;
    data.rcx = size;

    monitor_call(&data);

    return data.rcx;
}

void* pal_svsm_mmap(void* addr, size_t size, int prot, int flags, int fd, size_t offset){
    struct monitor_call_data data;
    data.rax = 0x4FFFFFFB;
    data.rbx = (uint64_t)addr;
    data.rcx = size;
    data.rdx = flags;
    data.r8 = (uint64_t)(int64_t)fd;
    data.r9 = offset;

    extended_monitor_call(&data);

    if (data.rcx == 0)
        return addr;

    return NULL;
}

int pal_svsm_set_tcb(PAL_TCB* tcb) {
  struct monitor_call_data data;
  data.rax = 0x4FFFFFFA;
  data.rbx = (uint64_t)tcb;

  monitor_call(&data);

  return 0;
}

int pal_svsm_mprotect(void* addr, uint64_t size, pal_prot_flags_t flags){
    struct monitor_call_data data;
    data.rax = 0x4FFFFFF9;
    data.rbx = (uint64_t)addr;
    data.rcx = size;
    data.rdx = flags;

    monitor_call(&data);

    return data.rcx;
}

int pal_svsm_guest_request(pal_svsm_guest_request_type_t type, void *arg, size_t size) {
    struct monitor_call_data data;
    data.rax = 0x4FFFFFF7;
    data.rbx = (int)type;
    data.rcx = (uint64_t)arg;
    data.rdx = size;
    monitor_call(&data);
    return data.rcx;
}

/* ========== [MPK-DEV] MPK 六接口实现 - 开始 ========== */

/*
 * 接口1: pal_svsm_mpk_pkey_alloc - 仅分配 pkey
 * 调用号 0x4FFFFFF1, 返回 rax=pkey, rcx=错误码
 */
int pal_svsm_mpk_pkey_alloc(void) {
    struct monitor_call_data data;
    data.rax = 0x4FFFFFF1;
    data.rbx = 0;
    data.rcx = 0;
    data.rdx = 0;
    monitor_call(&data);

    if (data.rcx != 0) {
        return -(int)data.rcx;  /* 失败: 返回负数错误码 */
    }
    return (int)data.rax;       /* 成功: 返回 pkey (1-15) */
}

/*
 * 接口2: pal_svsm_mpk_alloc - 分配带 pkey 标记的内存
 * 调用号 0x4FFFFFF3, rbx=addr, rcx=size, rdx=pkey
 */
int pal_svsm_mpk_alloc(void* addr, uint64_t size, uint32_t pkey) {
    struct monitor_call_data data;
    data.rax = 0x4FFFFFF3;
    data.rbx = (uint64_t)addr;
    data.rcx = size;
    data.rdx = (uint64_t)pkey;
    monitor_call(&data);

    return (int)data.rcx;  /* 0=成功, 非0=错误码 */
}

/*
 * 接口3: pal_svsm_mpk_enter_domain - 进入安全域
 * 调用号 0x4FFFFFF0, rbx=pkey
 */
int pal_svsm_mpk_enter_domain(uint32_t pkey) {
    struct monitor_call_data data;
    data.rax = 0x4FFFFFF0;
    data.rbx = (uint64_t)pkey;
    data.rcx = 0;
    data.rdx = 0;
    monitor_call(&data);

    return (int)data.rcx;  /* 0=成功, 非0=错误码 */
}

/*
 * 接口4: pal_svsm_mpk_exit_domain - 退出安全域
 * 调用号 0x4FFFFFEF, rbx=pkey
 */
int pal_svsm_mpk_exit_domain(uint32_t pkey) {
    struct monitor_call_data data;
    data.rax = 0x4FFFFFEF;
    data.rbx = (uint64_t)pkey;
    data.rcx = 0;
    data.rdx = 0;
    monitor_call(&data);

    return (int)data.rcx;  /* 0=成功, 非0=错误码 */
}

/*
 * 接口5: pal_svsm_mpk_free - 释放内存（不释放 pkey）
 * 调用号 0x4FFFFFF2, rbx=addr, rcx=size
 */
int pal_svsm_mpk_free(void* addr, uint64_t size) {
    struct monitor_call_data data;
    data.rax = 0x4FFFFFF2;
    data.rbx = (uint64_t)addr;
    data.rcx = size;
    data.rdx = 0;
    monitor_call(&data);

    return (int)data.rcx;  /* 0=成功, 非0=错误码 */
}

/*
 * 接口6: pal_svsm_mpk_free_pkey - 释放 pkey（可选同时释放内存）
 * 调用号 0x4FFFFFEE, rbx=pkey, rcx=addr, rdx=size
 */
int pal_svsm_mpk_free_pkey(uint32_t pkey, void* addr, uint64_t size) {
    struct monitor_call_data data;
    data.rax = 0x4FFFFFEE;
    data.rbx = (uint64_t)pkey;
    data.rcx = (uint64_t)addr;
    data.rdx = size;
    monitor_call(&data);

    return (int)data.rcx;  /* 0=成功, 非0=错误码 */
}

/*
 * 辅助: pal_svsm_mpk_query_pkru - 查询 PKRU 值
 * 调用号 0x4FFFFFED, 返回 rax=PKRU值
 */
uint32_t pal_svsm_mpk_query_pkru(void) {
    struct monitor_call_data data;
    data.rax = 0x4FFFFFED;
    data.rbx = 0;
    data.rcx = 0;
    data.rdx = 0;
    monitor_call(&data);

    return (uint32_t)data.rax;
}

/* MPK 调试打印辅助函数 */

void pal_svsm_debug_print(const char* str) {
    if (!str) return;
    while (*str) {
        pal_svsm_debug_putc(*str);
        str++;
    }
    /* 发送 '\0' 触发 Monitor 输出日志 */
    pal_svsm_debug_putc('\0');
}

void pal_svsm_debug_print_hex(uint64_t val) {
    static const char hex_chars[] = "0123456789abcdef";
    char buf[19];
    int i;
    buf[0] = '0';
    buf[1] = 'x';
    for (i = 0; i < 16; i++) {
        buf[2 + i] = hex_chars[(val >> (60 - i * 4)) & 0xF];
    }
    buf[18] = '\0';
    pal_svsm_debug_print(buf);
}

void pal_svsm_debug_print_dec(int val) {
    char buf[12];
    int i = 10;
    int neg = 0;
    unsigned int uval;
    buf[11] = '\0';
    if (val < 0) {
        neg = 1;
        uval = (unsigned int)(-(val + 1)) + 1;
    } else {
        uval = (unsigned int)val;
    }
    if (uval == 0) {
        pal_svsm_debug_putc('0');
        return;
    }
    while (uval > 0) {
        buf[i--] = '0' + (uval % 10);
        uval /= 10;
    }
    if (neg) {
        buf[i--] = '-';
    }
    pal_svsm_debug_print(&buf[i + 1]);
}

/* ========== [MPK-DEV] MPK 六接口实现 - 结束 ========== */

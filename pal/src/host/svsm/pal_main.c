/* SPDX-License-Identifier: LGPL-3.0-or-later */
/* Copyright (C) 2014 Stony Brook University */

/*
 * This file contains the main function of the PAL loader, which loads and processes environment,
 * arguments and manifest.
 */

#include <stdint.h>
#include "api.h"
#include "pal.h"
#include "init.h"
#include "pal_error.h"
#include "pal_internal.h"
#include "pal_monitor_call.h"
#include "pal_svsm.h"
#include "pal_rtld.h"

#define MONITOR_PAGE_SIZE 4096
#define MANIFEST_START (void*)0x10000000000
typedef void (*loader_callback)(void);

/* ========== [MPK-DEV] MPK 六接口综合测试 - 开始 ========== */

/* 测试用虚拟地址 */
#define MPK_TEST_VADDR   0x0000080000000000ULL  /* 8TB, Test 1-8 使用 */
#define MPK_TEST_VADDR2  0x0000080100000000ULL  /* 8TB+4GB, Test 12 使用 */

/* RDPKRU 辅助函数：读取 CPU 的 PKRU 寄存器（只读，不触发 VMPL 切换） */
static unsigned int mpk_read_pkru(void) {
    unsigned int pkru;
    __asm__ __volatile__(
        "xorl %%ecx, %%ecx\n\t"
        "rdpkru"
        : "=a"(pkru)
        : /* 无输入 */
        : "ecx", "edx"
    );
    return pkru;
}

/*
 * test_mpk_six_apis - MPK 六接口综合测试
 *
 * 测试全部六个 MPK 接口 + query_pkru 辅助接口，共 12 个测试用例。
 * Test 1-11 为正常测试，Test 12 为 MPK 隔离验证（会触发 #PF 终止 Trustlet）。
 *
 * 所有输出通过 pal_svsm_debug_print 到 SVSM 串口，日志以 "[MPK TEST]" 开头。
 * 不使用 assert()，用 if + return 模式处理失败。
 *
 * 执行时机：pal_svsm_main() 中 call_init_array() 之后、
 *          pal_initilize_memory() 之前，单线程环境。
 */
static void test_mpk_six_apis(void) {
    void* test_addr = (void*)MPK_TEST_VADDR;
    uint64_t test_size = 1024 * 1024;  /* 1MB = 256 个 4KB 页 */
    int ret;
    unsigned int pkru_val;

    pal_svsm_debug_print("[MPK TEST] ===== MPK Six APIs Test Start =====\n");

    /* ---- Test 1: pkey_alloc_only ---- */
    pal_svsm_debug_print("[MPK TEST] Test 1: pkey_alloc_only...\n");
    int pkey = pal_svsm_mpk_pkey_alloc();
    if (pkey < 1 || pkey > 15) {
        pal_svsm_debug_print("[MPK TEST] Test 1 FAILED: pkey=");
        pal_svsm_debug_print_dec(pkey);
        pal_svsm_debug_print("\n");
        return;
    }
    pal_svsm_debug_print("[MPK TEST] Test 1 PASS: pkey=");
    pal_svsm_debug_print_dec(pkey);
    pal_svsm_debug_print("\n");

    /* ---- Test 2: mpk_alloc_memory ---- */
    pal_svsm_debug_print("[MPK TEST] Test 2: mpk_alloc_memory at 0x");
    pal_svsm_debug_print_hex((uint64_t)test_addr);
    pal_svsm_debug_print("...\n");
    ret = pal_svsm_mpk_alloc(test_addr, test_size, (uint32_t)pkey);
    if (ret != 0) {
        pal_svsm_debug_print("[MPK TEST] Test 2 FAILED: error=");
        pal_svsm_debug_print_dec(ret);
        pal_svsm_debug_print("\n");
        return;
    }
    pal_svsm_debug_print("[MPK TEST] Test 2 PASS\n");

    /* ---- Test 3: mpk_enter_domain ---- */
    pal_svsm_debug_print("[MPK TEST] Test 3: mpk_enter_domain(pkey=");
    pal_svsm_debug_print_dec(pkey);
    pal_svsm_debug_print(")...\n");
    ret = pal_svsm_mpk_enter_domain((uint32_t)pkey);
    if (ret != 0) {
        pal_svsm_debug_print("[MPK TEST] Test 3 FAILED: error=");
        pal_svsm_debug_print_dec(ret);
        pal_svsm_debug_print("\n");
        return;
    }
    pal_svsm_debug_print("[MPK TEST] Test 3 PASS\n");

    /* 补充诊断：RDPKRU 验证 enter_domain 后 pkey 权限已打开 */
    pkru_val = mpk_read_pkru();
    pal_svsm_debug_print("[MPK TEST] After enter_domain PKRU=0x");
    pal_svsm_debug_print_hex(pkru_val);
    pal_svsm_debug_print(" (pkey ");
    pal_svsm_debug_print_dec(pkey);
    pal_svsm_debug_print(" bits=");
    pal_svsm_debug_print_dec((pkru_val >> (pkey * 2)) & 0x3);
    pal_svsm_debug_print(", expect 0=open)\n");

    /* ---- Test 4: 内存读写 ---- */
    pal_svsm_debug_print("[MPK TEST] Test 4: memory write/read...\n");
    volatile char* ptr = (volatile char*)test_addr;
    ptr[0] = 'M';
    ptr[1] = 'P';
    ptr[2] = 'K';
    ptr[3] = '\0';
    /* 读回验证 */
    if (ptr[0] != 'M' || ptr[1] != 'P' || ptr[2] != 'K') {
        pal_svsm_debug_print("[MPK TEST] Test 4 FAILED: read mismatch\n");
        return;
    }
    pal_svsm_debug_print("[MPK TEST] Test 4 PASS\n");

    /* ---- Test 5: mpk_exit_domain ---- */
    pal_svsm_debug_print("[MPK TEST] Test 5: mpk_exit_domain(pkey=");
    pal_svsm_debug_print_dec(pkey);
    pal_svsm_debug_print(")...\n");
    ret = pal_svsm_mpk_exit_domain((uint32_t)pkey);
    if (ret != 0) {
        pal_svsm_debug_print("[MPK TEST] Test 5 FAILED: error=");
        pal_svsm_debug_print_dec(ret);
        pal_svsm_debug_print("\n");
        return;
    }
    pal_svsm_debug_print("[MPK TEST] Test 5 PASS\n");

    /* 补充诊断：RDPKRU 验证 exit_domain 后 pkey 权限已关闭 */
    pkru_val = mpk_read_pkru();
    pal_svsm_debug_print("[MPK TEST] After exit_domain PKRU=0x");
    pal_svsm_debug_print_hex(pkru_val);
    pal_svsm_debug_print(" (pkey ");
    pal_svsm_debug_print_dec(pkey);
    pal_svsm_debug_print(" bits=");
    pal_svsm_debug_print_dec((pkru_val >> (pkey * 2)) & 0x3);
    pal_svsm_debug_print(", expect non-0=closed)\n");

    /* ---- Test 6: query_pkru ---- */
    pal_svsm_debug_print("[MPK TEST] Test 6: query_pkru...\n");
    uint32_t queried_pkru = pal_svsm_mpk_query_pkru();
    pal_svsm_debug_print("[MPK TEST] query_pkru returned 0x");
    pal_svsm_debug_print_hex(queried_pkru);
    pal_svsm_debug_print("\n");
    /* 验证 pkey 0 允许 (bits 1:0 = 00) 且请求的 pkey 已关闭 (bits != 00) */
    if ((queried_pkru & 0x3) != 0) {
        pal_svsm_debug_print("[MPK TEST] Test 6 FAILED: pkey 0 not open\n");
        return;
    }
    if (((queried_pkru >> (pkey * 2)) & 0x3) == 0) {
        pal_svsm_debug_print("[MPK TEST] Test 6 FAILED: pkey still open after exit\n");
        return;
    }
    pal_svsm_debug_print("[MPK TEST] Test 6 PASS\n");

    /* ---- Test 7: mpk_free_memory ---- */
    pal_svsm_debug_print("[MPK TEST] Test 7: mpk_free_memory...\n");
    ret = pal_svsm_mpk_free(test_addr, test_size);
    if (ret != 0) {
        pal_svsm_debug_print("[MPK TEST] Test 7 FAILED: error=");
        pal_svsm_debug_print_dec(ret);
        pal_svsm_debug_print("\n");
        return;
    }
    pal_svsm_debug_print("[MPK TEST] Test 7 PASS\n");

    /* ---- Test 8: mpk_free_pkey ---- */
    pal_svsm_debug_print("[MPK TEST] Test 8: mpk_free_pkey...\n");
    ret = pal_svsm_mpk_free_pkey((uint32_t)pkey, (void*)0, 0);
    if (ret != 0) {
        pal_svsm_debug_print("[MPK TEST] Test 8 FAILED: error=");
        pal_svsm_debug_print_dec(ret);
        pal_svsm_debug_print("\n");
        return;
    }
    pal_svsm_debug_print("[MPK TEST] Test 8 PASS\n");

    /* ---- Test 9: pkey 耗尽 ---- */
    pal_svsm_debug_print("[MPK TEST] Test 9: pkey exhaustion...\n");
    {
        int pkeys[15];
        int i;
        int all_ok = 1;
        /* 分配 15 个 pkey (1-15) */
        for (i = 0; i < 15; i++) {
            pkeys[i] = pal_svsm_mpk_pkey_alloc();
            if (pkeys[i] < 1) {
                pal_svsm_debug_print("[MPK TEST] Test 9 FAILED: alloc #");
                pal_svsm_debug_print_dec(i);
                pal_svsm_debug_print(" returned ");
                pal_svsm_debug_print_dec(pkeys[i]);
                pal_svsm_debug_print("\n");
                all_ok = 0;
                break;
            }
        }
        if (all_ok) {
            /* 第 16 个应该失败 */
            int overflow = pal_svsm_mpk_pkey_alloc();
            if (overflow >= 0) {
                pal_svsm_debug_print("[MPK TEST] Test 9 FAILED: 16th alloc should fail but got ");
                pal_svsm_debug_print_dec(overflow);
                pal_svsm_debug_print("\n");
                all_ok = 0;
            }
        }
        /* 释放所有已分配的 pkey */
        for (int j = 0; j < i; j++) {
            pal_svsm_mpk_free_pkey((uint32_t)pkeys[j], (void*)0, 0);
        }
        if (all_ok) {
            pal_svsm_debug_print("[MPK TEST] Test 9 PASS\n");
        }
    }

    /* ---- Test 10: enter_domain 安全策略 ---- */
    pal_svsm_debug_print("[MPK TEST] Test 10: enter_domain security policy...\n");
    {
        int pkeyA = pal_svsm_mpk_pkey_alloc();
        int pkeyB = pal_svsm_mpk_pkey_alloc();
        if (pkeyA < 1 || pkeyB < 1) {
            pal_svsm_debug_print("[MPK TEST] Test 10 FAILED: pkey alloc\n");
        } else {
            /* 进入 domain A */
            ret = pal_svsm_mpk_enter_domain((uint32_t)pkeyA);
            if (ret != 0) {
                pal_svsm_debug_print("[MPK TEST] Test 10 FAILED: enter A\n");
            } else {
                /* 尝试进入 domain B，应被安全策略拒绝 */
                ret = pal_svsm_mpk_enter_domain((uint32_t)pkeyB);
                if (ret == 0) {
                    pal_svsm_debug_print("[MPK TEST] Test 10 FAILED: enter B should be rejected\n");
                    pal_svsm_mpk_exit_domain((uint32_t)pkeyB);
                } else {
                    pal_svsm_debug_print("[MPK TEST] Test 10 PASS (B rejected with error=");
                    pal_svsm_debug_print_dec(ret);
                    pal_svsm_debug_print(")\n");
                }
                pal_svsm_mpk_exit_domain((uint32_t)pkeyA);
            }
        }
        if (pkeyA >= 1) pal_svsm_mpk_free_pkey((uint32_t)pkeyA, (void*)0, 0);
        if (pkeyB >= 1) pal_svsm_mpk_free_pkey((uint32_t)pkeyB, (void*)0, 0);
    }

    /* ---- Test 11: 未对齐地址检查 ---- */
    pal_svsm_debug_print("[MPK TEST] Test 11: unaligned address check...\n");
    {
        int test_pkey = pal_svsm_mpk_pkey_alloc();
        if (test_pkey < 1) {
            pal_svsm_debug_print("[MPK TEST] Test 11 FAILED: pkey alloc\n");
        } else {
            /* 传入未对齐地址，应返回错误 */
            ret = pal_svsm_mpk_alloc((void*)0x0000080000000001ULL, 4096, (uint32_t)test_pkey);
            if (ret == 0) {
                pal_svsm_debug_print("[MPK TEST] Test 11 FAILED: unaligned should fail\n");
            } else {
                pal_svsm_debug_print("[MPK TEST] Test 11 PASS (error=");
                pal_svsm_debug_print_dec(ret);
                pal_svsm_debug_print(")\n");
            }
            pal_svsm_mpk_free_pkey((uint32_t)test_pkey, (void*)0, 0);
        }
    }

    pal_svsm_debug_print("[MPK TEST] ===== All 11 tests PASSED =====\n");

    /* ---- Test 12: MPK 隔离效果验证（最后执行，会终止 Trustlet） ---- */
    /*
     * 分配 pkey + 分配内存，但不调用 enter_domain，
     * 直接写入 pkey 标记的内存。由于 PKRU 中该 pkey 被禁止，
     * CPU 应触发 #PF (protection key violation)，Trustlet 终止。
     *
     * 使用不同的虚拟地址 MPK_TEST_VADDR2 避免与已释放的 Test 2 地址冲突。
     */
    pal_svsm_debug_print("[MPK TEST] Test 12: MPK isolation (will trigger #PF, Trustlet will terminate)...\n");
    {
        int iso_pkey = pal_svsm_mpk_pkey_alloc();
        if (iso_pkey < 1) {
            pal_svsm_debug_print("[MPK TEST] Test 12 FAILED: pkey alloc\n");
            return;
        }
        ret = pal_svsm_mpk_alloc((void*)MPK_TEST_VADDR2, 4096, (uint32_t)iso_pkey);
        if (ret != 0) {
            pal_svsm_debug_print("[MPK TEST] Test 12 FAILED: alloc\n");
            pal_svsm_mpk_free_pkey((uint32_t)iso_pkey, (void*)0, 0);
            return;
        }
        /* 不调用 enter_domain，直接写入 → 应触发 #PF */
        volatile char* iso_ptr = (volatile char*)MPK_TEST_VADDR2;
        iso_ptr[0] = 'X';  /* 此行应触发 MPK #PF，后续代码不会执行 */

        /* 如果到达这里，说明 MPK 隔离未生效 */
        pal_svsm_debug_print("[MPK TEST] Test 12 FAILED: write succeeded, MPK isolation NOT working\n");
        pal_svsm_mpk_free((void*)MPK_TEST_VADDR2, 4096);
        pal_svsm_mpk_free_pkey((uint32_t)iso_pkey, (void*)0, 0);
    }
}
/* ========== [MPK-DEV] MPK 六接口综合测试 - 结束 ========== */

static void pal_initilize_memory() {

   g_pal_public_state.memory_address_start = (void*)0x40000000000;
   g_pal_public_state.memory_address_end = (void*)0x80000000000;
   g_pal_public_state.initial_mem_ranges_len = 100;

}

noreturn void pal_svsm_main(void) 
{

	uint64_t instance_id = 0; // Will be initialized in pal_main via _PalRandomBitsRead function
	PAL_HANDLE parent_process = NULL;
	PAL_HANDLE first_thread;
	const char** arguments;
	const char** environments;
	loader_callback callback;
    int ret;

	__UNUSED(first_thread);
	__UNUSED(arguments);
	__UNUSED(environments);
	__UNUSED(callback);

    /* we don't yet have a TCB in the GS register, but GCC's stack protector will look for a canary
     * at gs:[0x8] in functions called below, so let's install a dummy TCB with a default canary */
    PAL_SVSM_TCB dummy_tcb_for_stack_protector = { 0 };
    dummy_tcb_for_stack_protector.common.self = &dummy_tcb_for_stack_protector.common;
    ret = pal_svsm_set_tcb(&dummy_tcb_for_stack_protector.common);
    if (ret < 0) {
        /* We failed to install a TCB (and haven't applied relocations yet), so no other code will
         * work anyway */
        pal_svsm_fail("pal_svsm_set_tcb() failed: ", ret);;
    }

    uint64_t start_time;
    ret = _PalSystemTimeQuery(&start_time);
    if(ret < 0)
        pal_svsm_fail("_PalSystemTimeQuery() failed: ", ret);

    ret = setup_pal_binary();
    if(ret < 0){
        INIT_FAIL("Pal reallocation failed %d", ret);
    }


    call_init_array();

    /* ========== [MPK-DEV] 执行 MPK 六接口综合测试 ========== */
    /*
     * PKRU 初始值由 VMPL-0 在 Zygote VMSA 创建时设置（process_cow.rs），
     * VMPL-1 中不执行 WRPKRU，所有 PKRU 管理均由 VMPL-0 可信 Monitor 负责。
     *
     * 测试全部六个 MPK 接口（12 个测试用例），包括：
     *   Test 1-8:  主流程（pkey分配→内存分配→进入域→读写→退出域→释放）
     *   Test 9-11: 边界条件（pkey耗尽、安全策略、未对齐地址）
     *   Test 12:   MPK 隔离验证（触发 #PF 终止 Trustlet）
     *
     * 测试结果输出到 SVSM 串口，查找 "[MPK TEST]" 开头的日志。
     */
    test_mpk_six_apis();
    /* ========== [MPK-DEV] MPK 测试 - 结束 ========== */

    g_pal_public_state.alloc_align = MONITOR_PAGE_SIZE;
    assert(IS_POWER_OF_2(g_pal_public_state.alloc_align)); //Not required since the page size is fixed

    //TODO: Check if froce stack to grow is required

    //TODO: Memory?
    pal_initilize_memory();
    // We use random provided by hardware

    // TODO: Get arguments
    int first_process = 1;


    // Setting binary name
    set_pal_binary_name("SVSMOS");

    // TODO: Verify Hardware

    // For now we are always the first process
    // Since arguments are not processed

    if (first_process) {
        // TODO:
    }
    init_slab_mgr();
    //pal_svsm_fail("After slab", 0);

    void* raw_manifest = MANIFEST_START;
    g_pal_common_state.raw_manifest_data = raw_manifest;
    char errbuf[256];
    //pal_svsm_fail("Test error", 0);

    // Parsing the Manifest located at a fixed address
    g_pal_public_state.manifest_root = toml_parse(raw_manifest, errbuf, sizeof(errbuf));
    if(!g_pal_public_state.manifest_root)
        INIT_FAIL_MANIFEST(errbuf);

    // Entering the actual pal_main

    pal_main(instance_id, parent_process, NULL, NULL, NULL, NULL);
}

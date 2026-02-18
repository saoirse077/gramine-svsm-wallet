
#include "libos_fs.h"
#include "libos_fs_pseudo.h"

#define __DEFINE_LIBOS_FS_PSEUDO_NODE(name, data, size) \
    static int name(struct libos_dentry* dent, char** out_data, size_t* out_size) { \
        __UNUSED(dent); \
        *out_data = (char*) data; \
        *out_size = size; \
        return 0; \
    }

#define __ADD_NODE(name, data) do{\
    node = pseudo_add_str(root, name, &data); \
    node->str.no_free = true; \
    node->perm = PSEUDO_PERM_LINK; \
    } while (0)

#define __ADD_DIR(name) struct pseudo_node* tmp = pseudo_add_dir(root, name); struct pseudo_node* root = tmp; (void)root;

#include "files/python__python.h"
#include "files/python__stdlibdotzip.h"
#include "files/lib__libcryptdotsodot1.h"
#include "files/lib__libuuiddotsodot1.h"
#include "files/lib__libffidotsodot8.h"
#include "files/lib__libexpatdotsodot1.h"
#include "files/lib__libzdotsodot1.h"
#include "files/lib__libbz2dotsodot1dot0.h"
#include "files/lib__libgdbmdotsodot6.h"
#include "files/lib__libgdbm_compatdotsodot4.h"
#include "files/lib__libssldotsodot3.h"
#include "files/lib__libcryptodotsodot3.h"
#include "files/lib__liblzmadotsodot5.h"
#include "files/lib__libsqlite3dotsodot0.h"
#include "files/lib__libcdotsodot6.h"
#include "files/lib__libmdotsodot6.h"
#include "files/lib__lddashlinuxdashx86dash64dotsodot2.h"
#include "files/lib__libpthreaddotsodot0.h"
#include "files/lib__libcpuiddotso.h"

__DEFINE_LIBOS_FS_PSEUDO_NODE(python__python_, python__python, python__python_len)
__DEFINE_LIBOS_FS_PSEUDO_NODE(python__stdlibdotzip_, python__stdlibdotzip, python__stdlibdotzip_len)
__DEFINE_LIBOS_FS_PSEUDO_NODE(lib__libcryptdotsodot1_, lib__libcryptdotsodot1, lib__libcryptdotsodot1_len)
__DEFINE_LIBOS_FS_PSEUDO_NODE(lib__libuuiddotsodot1_, lib__libuuiddotsodot1, lib__libuuiddotsodot1_len)
__DEFINE_LIBOS_FS_PSEUDO_NODE(lib__libffidotsodot8_, lib__libffidotsodot8, lib__libffidotsodot8_len)
__DEFINE_LIBOS_FS_PSEUDO_NODE(lib__libexpatdotsodot1_, lib__libexpatdotsodot1, lib__libexpatdotsodot1_len)
__DEFINE_LIBOS_FS_PSEUDO_NODE(lib__libzdotsodot1_, lib__libzdotsodot1, lib__libzdotsodot1_len)
__DEFINE_LIBOS_FS_PSEUDO_NODE(lib__libbz2dotsodot1dot0_, lib__libbz2dotsodot1dot0, lib__libbz2dotsodot1dot0_len)
__DEFINE_LIBOS_FS_PSEUDO_NODE(lib__libgdbmdotsodot6_, lib__libgdbmdotsodot6, lib__libgdbmdotsodot6_len)
__DEFINE_LIBOS_FS_PSEUDO_NODE(lib__libgdbm_compatdotsodot4_, lib__libgdbm_compatdotsodot4, lib__libgdbm_compatdotsodot4_len)
__DEFINE_LIBOS_FS_PSEUDO_NODE(lib__libssldotsodot3_, lib__libssldotsodot3, lib__libssldotsodot3_len)
__DEFINE_LIBOS_FS_PSEUDO_NODE(lib__libcryptodotsodot3_, lib__libcryptodotsodot3, lib__libcryptodotsodot3_len)
__DEFINE_LIBOS_FS_PSEUDO_NODE(lib__liblzmadotsodot5_, lib__liblzmadotsodot5, lib__liblzmadotsodot5_len)
__DEFINE_LIBOS_FS_PSEUDO_NODE(lib__libsqlite3dotsodot0_, lib__libsqlite3dotsodot0, lib__libsqlite3dotsodot0_len)
__DEFINE_LIBOS_FS_PSEUDO_NODE(lib__libcdotsodot6_, lib__libcdotsodot6, lib__libcdotsodot6_len)
__DEFINE_LIBOS_FS_PSEUDO_NODE(lib__libmdotsodot6_, lib__libmdotsodot6, lib__libmdotsodot6_len)
__DEFINE_LIBOS_FS_PSEUDO_NODE(lib__lddashlinuxdashx86dash64dotsodot2_, lib__lddashlinuxdashx86dash64dotsodot2, lib__lddashlinuxdashx86dash64dotsodot2_len)
__DEFINE_LIBOS_FS_PSEUDO_NODE(lib__libpthreaddotsodot0_, lib__libpthreaddotsodot0, lib__libpthreaddotsodot0_len)
__DEFINE_LIBOS_FS_PSEUDO_NODE(lib__libcpuiddotso_, lib__libcpuiddotso, lib__libcpuiddotso_len)

int init_static_fs_python() {
    struct pseudo_node* root = pseudo_add_root_dir("python"); (void)root;
    struct pseudo_node* node; (void)node;

    __ADD_NODE("python", python__python_);
    __ADD_NODE("stdlib.zip", python__stdlibdotzip_);

    return 0;
}

int init_static_fs_lib() {
    struct pseudo_node* root = pseudo_add_root_dir("lib"); (void)root;
    struct pseudo_node* node; (void)node;

    __ADD_NODE("libcrypt.so.1", lib__libcryptdotsodot1_);
    __ADD_NODE("libuuid.so.1", lib__libuuiddotsodot1_);
    __ADD_NODE("libffi.so.8", lib__libffidotsodot8_);
    __ADD_NODE("libexpat.so.1", lib__libexpatdotsodot1_);
    __ADD_NODE("libz.so.1", lib__libzdotsodot1_);
    __ADD_NODE("libbz2.so.1.0", lib__libbz2dotsodot1dot0_);
    __ADD_NODE("libgdbm.so.6", lib__libgdbmdotsodot6_);
    __ADD_NODE("libgdbm_compat.so.4", lib__libgdbm_compatdotsodot4_);
    __ADD_NODE("libssl.so.3", lib__libssldotsodot3_);
    __ADD_NODE("libcrypto.so.3", lib__libcryptodotsodot3_);
    __ADD_NODE("liblzma.so.5", lib__liblzmadotsodot5_);
    __ADD_NODE("libsqlite3.so.0", lib__libsqlite3dotsodot0_);
    __ADD_NODE("libc.so.6", lib__libcdotsodot6_);
    __ADD_NODE("libm.so.6", lib__libmdotsodot6_);
    __ADD_NODE("ld-linux-x86-64.so.2", lib__lddashlinuxdashx86dash64dotsodot2_);
    __ADD_NODE("libpthread.so.0", lib__libpthreaddotsodot0_);
    __ADD_NODE("libcpuid.so", lib__libcpuiddotso_);

    return 0;
}

int init_static_fs_dependencies() {
    struct pseudo_node* root = pseudo_add_root_dir("dependencies"); (void)root;
    struct pseudo_node* node; (void)node;


    return 0;
}

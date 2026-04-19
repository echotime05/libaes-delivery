# LibAES 交付版

LibAES 是一个用 C 语言实现的 AES-128 加密库，提供简洁的上下文式 API、ECB/CBC 两种工作模式、PKCS#7 自动填充，以及运行时 AES-NI 自动分发。

在支持 AES-NI 的 x86/x64 机器上，库会自动切换到硬件加速路径；在不支持 AES-NI 的平台或 CPU 上，会退回到纯 C 实现，保证可用性和兼容性。

## 主要特性

- 仅支持 AES-128，密钥长度固定为 16 字节。
- 支持 ECB 和 CBC 两种模式。
- 自动进行 PKCS#7 填充与去填充。
- 采用不透明上下文 `aes_context_t`，隐藏内部密钥调度和后端实现。
- 在 x86/x64 上自动探测 AES-NI，运行时选择硬件加速或纯 C fallback。
- 提供安全随机 IV 生成函数。
- 提供单元测试、集成测试、示例程序和性能基准程序。

## 支持范围与限制

当前版本的库适合“通用 AES-128 加/解密”场景，但不包含下面这些能力：

- 不支持 AES-192 / AES-256
- 不支持 CTR / GCM / CCM / XTS 等其他模式
- 不提供认证加密，也不负责消息完整性校验
- 不提供流式 API，所有接口都以整块缓冲区为单位

如果你需要完整的认证加密能力，建议在本库外层再配合 HMAC，或者直接选择 AEAD 方案。

## 目录结构

```text
.
├── inc/              公共头文件
│   ├── aes.h         内部 AES 原语
│   └── aes_lib.h     对外公开 API
├── src/              核心实现
│   ├── aes.c         纯 C AES 实现
│   ├── aes_ni.c      AES-NI 实现
│   ├── modes.c       ECB/CBC、填充、上下文管理
│   └── util.c        文件大小等工具函数
├── examples/         示例与基准程序
│   ├── test_lib.c    API 使用示例及大块数据（8MB）吞吐量基准测试
│   ├── bench.c       小数据块（32 字节）纳秒级延迟性能测试
│   ├── bench_soft.c  纯 C fallback 性能测试
│   └── bench_openssl.c 工业级 OpenSSL 基准对比测试（需 libcrypto）
├── tests/            自动化测试
│   ├── test.c
│   ├── test_runner.c
│   └── fixtures/     测试数据
├── Makefile          构建脚本
├── CHANGELOG.md      变更记录
└── LICENSE           许可证
```

## 构建依赖

构建脚本默认使用以下工具：

- `gcc`
- `ar`
- `make`

在 Windows 上，推荐使用 MSYS2 / MinGW-w64 环境。Makefile 会在 Windows 上自动链接 `bcrypt`，用于安全随机数生成。

## 快速开始

### 1. 构建静态库

```bash
make lib
```

如果只执行：

```bash
make
```

效果与 `make lib` 相同，会生成 `build/libaes.a`。

### 2. 运行自动化测试

```bash
make test_lib
```

该目标会编译并运行完整测试套件，覆盖：

- GF(2^8) 乘法
- S-box / Inv S-box
- ShiftRows / InvShiftRows
- Key Schedule
- MixColumns / InvMixColumns
- 单块加密 / 解密
- ECB / CBC 整体验证

### 3. 运行示例程序与大块数据吞吐测试

```bash
make example
```

这会编译并运行 `examples/test_lib.c`，展示基本 API 用法，并测试 8MB 数据的 ECB 和 CBC 加解密吞吐量（MB/s）。
示例会初始化上下文、执行 ECB 与 CBC 加解密，并验证明文可正确恢复。

### 4. 运行性能基准测试

本项目包含多个不同维度的性能测试，你可以通过以下命令执行：

**小块数据（32 字节）纳秒级延迟测试**
```bash
make bench
```
测试 AES-128 加解密一个小块时的精确纳秒延迟，可以观察到底层函数调用开销。

**纯 C 实现性能测试 (禁用 AES-NI)**
```bash
make bench-soft
```
这会强制走纯 C 的软实现分支，用于对比硬件加速与软件回退的性能差异。

**OpenSSL 工业级密码库基准对比**
```bash
make bench-openssl
```
（注：需要系统安装了 OpenSSL / `libcrypto`）
这会编译并执行 `examples/bench_openssl.c`，包含：
- OpenSSL AES-128 (ECB/CBC) 的极端吞吐量性能（利用指令级并行）。
- OpenSSL DES 和 3DES 的纯软计算性能，用以证明简单的 AES-NI 包装依然在速度上超越被硬件淘汰的旧算法。

### 5. 清理构建产物

```bash
make clean
```

会删除 `obj/` 和 `build/` 目录。

## 集成到你的项目

### 头文件与链接

在你的工程里加入 `inc/` 目录作为头文件搜索路径，然后链接 `build/libaes.a`。

示例：

```bash
gcc -I inc your_app.c -L build -laes -o your_app
```

在 Windows 的 MinGW / MSYS2 环境中，通常还需要链接 `bcrypt`：

```bash
gcc -I inc your_app.c -L build -laes -lbcrypt -o your_app.exe
```

### 公开头文件

外部项目只需要包含：

```c
#include "aes_lib.h"
```

## API 概览

### 错误码

| 错误码 | 说明 |
|---|---|
| `AES_SUCCESS` | 操作成功 |
| `AES_ERR_INVALID_PARAM` | 参数无效，例如空指针或模式参数不合法 |
| `AES_ERR_BUFFER_TOO_SMALL` | 输出缓冲区不足 |
| `AES_ERR_INVALID_PADDING` | 解密时检测到无效填充 |
| `AES_ERR_OUT_OF_MEMORY` | 内存分配失败 |

### 工作模式

| 模式 | 说明 |
|---|---|
| `AES_MODE_ECB` | 电子密码本模式。简单直接，但不适合重复结构明显的数据。 |
| `AES_MODE_CBC` | 密码分组链接模式。需要 16 字节 IV，适合大多数通用场景。 |

### 函数列表

| 函数 | 说明 |
|---|---|
| `aes_init` | 初始化 AES 上下文，加载 128 位密钥 |
| `aes_free` | 释放上下文 |
| `aes_get_padded_len` | 计算 PKCS#7 填充后的输出长度 |
| `aes_encrypt` | 对输入缓冲区加密 |
| `aes_decrypt` | 对输入缓冲区解密 |
| `aes_generate_iv` | 生成 16 字节安全随机 IV |

## 使用方式

### 典型流程

1. 准备 16 字节 AES-128 密钥。
2. 调用 `aes_init` 创建上下文。
3. 使用 `aes_get_padded_len` 预估输出缓冲区大小。
4. 调用 `aes_encrypt` 或 `aes_decrypt`。
5. 完成后调用 `aes_free` 释放上下文。

### 参数约定

- `in` / `out` 都是原始字节缓冲区，库不会替你分配输出内存。
- `out_len` 是输入/输出参数，传入时表示输出缓冲区容量，返回时表示实际写入长度。
- `AES_MODE_ECB` 模式下可以直接传 `NULL` 作为 `iv`。
- `AES_MODE_CBC` 模式下 `iv` 必须指向 16 字节缓冲区，并且解密时要使用与加密相同的 IV。
- 如果输出缓冲区不足，接口会返回 `AES_ERR_BUFFER_TOO_SMALL`。
- 如果解密时发现填充异常，接口会返回 `AES_ERR_INVALID_PADDING`。

### 示例代码

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aes_lib.h"

int main(void) {
    const uint8_t key[16] = {
        0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6,
        0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c
    };

    const char *plaintext = "Hello, AES Library!";
    size_t in_len = strlen(plaintext);

    aes_context_t *ctx = NULL;
    if (aes_init(&ctx, key) != AES_SUCCESS) {
        fprintf(stderr, "aes_init failed\n");
        return 1;
    }

    size_t out_len = aes_get_padded_len(in_len);
    uint8_t *cipher = malloc(out_len);
    uint8_t *recovered = malloc(out_len + 1);
    if (!cipher || !recovered) {
        fprintf(stderr, "malloc failed\n");
        aes_free(ctx);
        free(cipher);
        free(recovered);
        return 1;
    }

    if (aes_encrypt(ctx,
                    AES_MODE_ECB,
                    NULL,
                    (const uint8_t *)plaintext,
                    in_len,
                    cipher,
                    &out_len) != AES_SUCCESS) {
        fprintf(stderr, "encrypt failed\n");
        aes_free(ctx);
        free(cipher);
        free(recovered);
        return 1;
    }

    size_t dec_len = out_len;
    if (aes_decrypt(ctx,
                    AES_MODE_ECB,
                    NULL,
                    cipher,
                    out_len,
                    recovered,
                    &dec_len) != AES_SUCCESS) {
        fprintf(stderr, "decrypt failed\n");
        aes_free(ctx);
        free(cipher);
        free(recovered);
        return 1;
    }

    recovered[dec_len] = '\0';
    printf("recovered: %s\n", recovered);

    aes_free(ctx);
    free(cipher);
    free(recovered);
    return 0;
}
```

### CBC 模式下的 IV 用法

CBC 模式必须传入 16 字节 IV。IV 不需要保密，但必须对每次加密都保持唯一且不可预测。

```c
uint8_t iv[16];
aes_generate_iv(iv);

aes_encrypt(ctx,
            AES_MODE_CBC,
            iv,
            input,
            input_len,
            output,
            &output_len);
```

解密时需要使用同一个 IV：

```c
aes_decrypt(ctx,
            AES_MODE_CBC,
            iv,
            ciphertext,
            ciphertext_len,
            plaintext,
            &plaintext_len);
```

## 模式与填充说明

### PKCS#7 填充

库会在加密前自动做 PKCS#7 填充，解密时自动去除填充。你不需要手工补齐到 16 字节。

这意味着：

- 即使明文长度正好是 16 的倍数，也会额外添加一整块填充
- 输出缓冲区应按 `aes_get_padded_len(in_len)` 预先分配

### ECB

ECB 没有 IV，调用时传 `NULL` 即可。

适合：

- 只做教学演示
- 只处理完全随机、短小、无结构的数据

不适合：

- 重复内容明显的数据
- 大多数生产加密场景

### CBC

CBC 需要 16 字节 IV。推荐做法是：

- 每次加密时都生成新的随机 IV
- 将 IV 与密文一起保存或传输

这也是本库默认更推荐的模式。

## 性能与构建建议

Makefile 默认使用：

```bash
-g -Wall
```

这组参数更偏向开发和调试：

- `-g` 会保留调试符号，便于断点和栈回溯
- `-Wall` 只是开启更多编译警告，不会提升速度

如果你要测性能，建议使用发布构建：

```bash
make "CFLAGS=-O3 -DNDEBUG" bench
make "CFLAGS=-O3 -DNDEBUG" bench-soft
```

可选地，还可以根据目标机器继续尝试：

```bash
make "CFLAGS=-O3 -DNDEBUG -march=native" bench
```

说明：

- `bench` 测的是库的公开 API 和自动分发结果
- `bench-soft` 测的是纯 C fallback，通常会明显慢于 AES-NI
- `bench-soft` 适合做“软件路径基线”对比，而不是追求高吞吐

## 安全说明

- CBC 模式必须使用新的、不可预测的 IV。
- 本库提供的 `aes_generate_iv` 使用系统安全随机源，而不是 `rand()`。
  - Windows：`BCryptGenRandom`
  - 类 Unix 平台：`/dev/urandom`
- 本库只提供加密与解密，不提供消息认证。
- 如果你的业务需要防篡改，请使用 AEAD 方案，或在密文外层增加完整性校验。
- 纯 C fallback 主要用于兼容性和对比测试；在更高安全要求的场景中，应结合部署环境进一步评估侧信道风险。

## 测试

建议至少跑以下目标：

```bash
make test_lib
make bench
make bench-soft
```

测试覆盖了核心数学原语、轮函数、单块加解密，以及 ECB / CBC 的端到端流程。

## 版本与变更

当前发布基线见 `CHANGELOG.md`。

## 许可证

本项目采用 MIT 许可证，详见 `LICENSE`。

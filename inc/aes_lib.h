#ifndef AES_LIB_H
#define AES_LIB_H

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <stddef.h>

    /**
     * @brief AES 错误码定义
     */
    typedef enum
    {
        AES_SUCCESS = 0,               ///< 操作成功
        AES_ERR_INVALID_PARAM = -1,    ///< 无效参数（如空指针）
        AES_ERR_BUFFER_TOO_SMALL = -2, ///< 输出缓冲区太小
        AES_ERR_INVALID_PADDING = -3,  ///< 解密时检测到无效填充
        AES_ERR_OUT_OF_MEMORY = -4     ///< 内存分配失败
    } aes_status_t;

    /**
     * @brief AES 工作模式
     */
    typedef enum
    {
        AES_MODE_ECB, ///< 电子密码本模式
        AES_MODE_CBC  ///< 密码分组链接模式
    } aes_mode_t;

    /**
     * @brief AES 上下文对象（不透明指针，隐藏内部实现）
     */
    typedef struct aes_context aes_context_t;

    /**
     * @brief 初始化 AES 上下文
     * @param ctx 返回的上下文指针
     * @param key 128 位密钥 (16 字节)
     * @return aes_status_t
     */
    aes_status_t aes_init(aes_context_t **ctx, const uint8_t *key);

    /**
     * @brief 释放 AES 上下文
     * @param ctx 上下文指针
     */
    void aes_free(aes_context_t *ctx);

    /**
     * @brief 获取加密后的预期缓冲区大小（包含 PKCS7 填充）
     * @param in_len 明文长度
     * @return 密文所需长度
     */
    size_t aes_get_padded_len(size_t in_len);

    /**
     * @brief 加密数据
     * @param ctx AES 上下文
     * @param mode 加密模式 (ECB/CBC)
     * @param iv 初始向量 (CBC 模式需要 16 字节，ECB 模式忽略)
     * @param in 输入明文
     * @param in_len 明文长度
     * @param out 输出密文缓冲区
     * @param out_len 输入为缓冲区大小，输出为实际密文长度
     * @return aes_status_t
     */
    aes_status_t aes_encrypt(aes_context_t *ctx,
                             aes_mode_t mode,
                             const uint8_t *iv,
                             const uint8_t *in,
                             size_t in_len,
                             uint8_t *out,
                             size_t *out_len);

    /**
     * @brief 解密数据
     * @param ctx AES 上下文
     * @param mode 解密模式 (ECB/CBC)
     * @param iv 初始向量 (CBC 模式需要 16 字节，ECB 模式忽略)
     * @param in 输入密文
     * @param in_len 密文长度
     * @param out 输出明文缓冲区
     * @param out_len 输入为缓冲区大小，输出为实际明文长度
     * @return aes_status_t
     */
    aes_status_t aes_decrypt(aes_context_t *ctx,
                             aes_mode_t mode,
                             const uint8_t *iv,
                             const uint8_t *in,
                             size_t in_len,
                             uint8_t *out,
                             size_t *out_len);

    /**
     * @brief 生成随机初始向量 (IV)
     * @param iv 16 字节缓冲区
     */
    void aes_generate_iv(uint8_t *iv);

#ifdef __cplusplus
}
#endif

#endif // AES_LIB_H

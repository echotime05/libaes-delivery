# Changelog

All notable changes to this project will be documented in this file.

## [1.0.0] - 2026-04-19

### Added
- 核心 AES-128 加密/解密算法实现。
- 支持 ECB 和 CBC 加密模式。
- 引入 `aes_context_t` 上下文管理，实现 API 的封装与隐藏。
- 支持 PKCS7 自动填充方案。
- 提供随机 IV (Initial Vector) 生成功能。
- 完整的交付级构建系统 (Makefile)。
- 包含单元测试与集成演示示例。

### Changed
- 从原始演示 DEMO 重构为标准化的 C 语言库。
- 解耦了算法逻辑与文件 I/O，支持纯内存缓冲区操作。

### Security
- ⚠️ 提醒：当前实现主要用于教学与常规集成，未进行抗侧信道攻击优化。

# Changelog

## Unreleased

- 新增《直播姬插件开发与兼容指南（v0.1）》（`docs/plugin-development.md`）、兼容性矩阵（`docs/compatibility.md`）与插件 ID 登记表（`docs/plugin-registry.md`）；根 README 增加开发文档入口。

## spout2-v1.0.0 — 2026-12-19

`dsh-spout2` 首个公开版本。

- 注册 OBS 源 `spout_capture`（中文显示名「Spout2 捕获」），不依赖 Qt，仅实现 source。
- 通过 Spout2 共享纹理接收发送端画面；支持自动选择第一个可用发送端或固定发送端名称。
- 提供「SpoutSenders」「合成模式」「寻找新来源速率」属性，可在直播姬插件管理器的 OBS 属性面板中编辑。
- 支持场景 JSON 的 `settings` 以及可选的 sidecar 配置（`%LOCALAPPDATA%\dsh-spout2\settings.ini` 或 `DSH_SPOUT2_CONFIG`）。
- sidecar 在源创建/更新时读取，并在运行时约每 500 ms 轮询一次；发送端退出后可等待并自动重连。
- 已在 bilibili 直播姬 8.17.1.11402（libobs 32.0.4，64 位）中实测：加载模块、创建源、发现 640×360 发送端、渲染画面与自动重连。

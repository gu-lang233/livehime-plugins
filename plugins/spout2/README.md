# dsh-spout2 — 直播姬 Spout2 捕获插件

无 Qt、仅实现 source 的 **Spout2 画面接收插件**，适用于 **bilibili 直播姬
8.17.1.11402（libobs 32.0.4，64 位）**。它注册 OBS 源 `spout_capture`，
中文显示名为「Spout2 捕获」。

![dsh-spout2 在直播姬插件管理器中的属性面板](docs/images/manager-properties.png)

> 属性编辑请使用另一个项目 [livehime-plugin-manager](https://github.com/gu-lang233/livehime-plugin-manager)；
> 本插件不提供独立的 Qt 配置窗口。

## 功能

- 通过 Spout2 共享纹理接收发送端画面，支持自动选择第一个可用发送端或指定固定发送端。
- Spout2 接收器不依赖 Qt，可直接被直播姬的自定义 libobs 前端加载。
- 提供三项属性：`SpoutSenders`（发送端）、`合成模式`、`寻找新来源速率`。
- 支持场景 JSON 的 `settings`，也支持可选的 sidecar 配置文件
  `%LOCALAPPDATA%\dsh-spout2\settings.ini`（可用环境变量 `DSH_SPOUT2_CONFIG` 覆盖路径）。
- 发送端启动、退出、重新启动后可自动发现/重连；sidecar 变更在运行时约每 500 ms 轮询。

## 发行包内容

解压 `dsh-spout2-v1.0.0.zip` 后得到：

```text
dsh-spout2/
  plugins/
    dsh-spout2.dll
    SpoutLibrary.dll
  data/
    plugins/
      dsh-spout2/
        locale/
          en-US.ini
          zh-CN.ini
  docs/
    usage.md
    images/manager-properties.png
  README.md
  LICENSE
  THIRD_PARTY_NOTICES.md
  LICENSES/BSD-2-Clause-Spout2.txt
  CHANGELOG.md
```

目录结构直接对应直播姬安装目录：

- `plugins\dsh-spout2.dll`、`plugins\SpoutLibrary.dll` → 直播姬版本目录的 `plugins\`
- `data\plugins\dsh-spout2\...` → 直播姬版本目录的 `data\plugins\dsh-spout2\`

直播姬版本目录是包含 `livehime.exe` 的目录，例如
`D:\bilibili直播姬\livehime\8.17.1.11402`。

## 安装

1. 完全退出直播姬（以及正在使用该插件的进程/管理器）。
2. 把发行包里的 `plugins` 和 `data` 两个文件夹复制到直播姬版本目录，提示同名文件时选择覆盖；
   或者在直播姬插件管理器中点击「安装插件包...」，选择解压后的 `dsh-spout2` 文件夹。
3. 启动直播姬。

安装不会自动向场景添加源。请用直播姬插件管理器（另一个仓库）：

1. 打开管理器的「属性面板」页；
2. 插件模块选择 `dsh-spout2.dll`；
3. 属性类型选择 `Spout2 捕获 (spout_capture) [input]`；
4. 点击「添加到直播姬」，管理器会在当前场景中新建「Spout2 捕获」源并自动刷新实例；
5. 修改属性后点击「应用到场景」保存到场景 JSON（管理器同时会备份原文件，并同步 Spout2 sidecar）。

## 使用

- 默认发送端为 `usefirstavailablesender`（自动取第一个可用 Spout2 发送端）。
- 在属性面板的 **SpoutSenders** 中选择固定发送端；**合成模式** 可选不透明 / Alpha /
  默认 / 预乘 Alpha；**寻找新来源速率** 可选疯狂（1 ms）/ 快（100 ms）/ 一般（500 ms）/ 慢（1000 ms）。
- 任何能发布 Spout2 发送端的程序都可以作为画面来源，例如带 Spout2 输出插件的 OBS、
  VTube Studio、TouchDesigner、Resolume 等。
- 修改属性前请退出直播姬；直播姬运行期间写入场景文件不会自动刷新内存中的场景，且可能被覆盖。

详细的配置、sidecar 规则、排错和卸载说明见 [`docs/usage.md`](docs/usage.md)。

## 兼容性说明

- 实测：直播姬能加载插件、创建 `spout_capture` 源、等待发送端、发现 640×360 测试发送端并渲染画面；
  发送端退出可复位，重新启动后可再次接入。
- OBS 原版 `win-spout.dll` 不能直接装进直播姬：它依赖 Qt 与 OBS 的 `obs-frontend-api`，
  且同样注册 `spout_capture`。请以 OBS 作为发送端，直播姬使用本插件作为接收端。
- 本插件仅提供 source，不提供 Spout2 输出或滤镜。
- 需 64 位发送端与 64 位 `SpoutLibrary.dll`；`SpoutLibrary.dll` 必须与 `dsh-spout2.dll` 同目录。
- 直播姬升级到新版本目录后需要重新安装插件；若宿主 libobs ABI 变化，需重新构建。

## 从源码构建

在仓库根目录：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
```

如未自动找到直播姬：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1 `
  -LivehimeDir "D:\bilibili直播姬\livehime\8.17.1.11402"
```

输出为 `build\spout2\dsh-spout2.dll`。构建依赖 VS2022 x64 工具链、本机直播姬的
`obs.dll`（用于生成 `obs.lib`）、仓库内自带的 OBS 32.0.4 libobs 头文件以及
SpoutLibrary 头文件/导入库。详见
[仓库根目录 README](https://github.com/gu-lang233/livehime-plugins#从源码构建)。

## 许可证

`dsh-spout2` 按 **GPL-2.0-only** 发布。Spout2 采集逻辑改编自 Off World Live 的
`obs-spout2-plugin` 1.9.0（GPL-2.0-only）；OBS 头文件为 GPL-2.0-or-later；
Spout2 / SpoutLibrary 为 BSD-2-Clause。详见 `THIRD_PARTY_NOTICES.md`、
`LICENSE` 与 `LICENSES/`。

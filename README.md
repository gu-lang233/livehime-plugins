# 直播姬插件合集（livehime-plugins）

面向 **bilibili 直播姬（64 位）** 的第三方开源插件合集。每个插件在
`plugins/<name>/` 下独立维护，拥有自己的源码、文档和发行包。

> 非官方项目：与 bilibili、OBS Project、Off World Live 及 Spout2 作者均无隶属关系。

## 插件列表

| 插件 | 类型 | 当前版本 | 说明 |
|---|---|---|---|
| [`dsh-spout2`](plugins/spout2/README.md) | OBS 视频源 `spout_capture`（中文显示名「Spout2 捕获」） | v1.0.0 | 无 Qt 的 Spout2 画面接收插件，为直播姬自定义前端环境适配 |
| [`dsh-python`](plugins/python/README.md) | OBS input `dsh_python_script`（中文显示名「Python 脚本」） | v1.1.0 | OBS 风格的 Python 脚本加载器：在直播姬源实例中运行 `obspython` 脚本，并提供常用 OBS 前端接口的直播姬兼容层 |

### dsh-spout2 截图

下图是 `dsh-spout2` 在直播姬插件管理器属性面板中的样子（管理器是独立仓库
[`livehime-plugin-manager`](https://github.com/gu-lang233/livehime-plugin-manager)）：

![dsh-spout2 属性面板](plugins/spout2/docs/images/manager-properties.png)

### dsh-python

`dsh-python` 把 OBS Studio 32.0.4 的 `obs-scripting` Python 层带到直播姬：
每个 `dsh_python_script` 源实例承载一个 `.py` 脚本，脚本使用与 OBS 相同的
`import obspython as obs` 与 `script_*` 入口；脚本自己的属性与加载器分组一起
显示在插件管理器的 OBS 属性面板中。v1.1.0 补齐了 OBS 前端绑定，并为直播姬
提供常用兼容：`obs_frontend_get_current_scene()`，以及在直播姬 UI 线程派发的
`OBS_FRONTEND_EVENT_FINISHED_LOADING` 回调，可运行按 OBS 事件模型自动把浏览器源
加入当前场景的脚本（如 `obs_netease_card.py`）。需要本机安装 **Python 3.13（64 位）**
（发行包不含解释器），不需要把 Python 加入 `PATH`。宿主自带的
`obs-frontend-api.dll` 是运行时依赖，不随发行包分发。详见
[`plugins/python/README.md`](plugins/python/README.md) 与
[`plugins/python/docs/usage.md`](plugins/python/docs/usage.md)。

## 下载与安装

- `dsh-python` 发行版页面：[python-v1.1.0](https://github.com/gu-lang233/livehime-plugins/releases/tag/python-v1.1.0)
- `dsh-python` 发行包：[`dsh-python-v1.1.0.zip`](https://github.com/gu-lang233/livehime-plugins/releases/download/python-v1.1.0/dsh-python-v1.1.0.zip)
- `dsh-spout2` 发行版页面：[spout2-v1.0.0](https://github.com/gu-lang233/livehime-plugins/releases/tag/spout2-v1.0.0)
- `dsh-spout2` 发行包：[`dsh-spout2-v1.0.0.zip`](https://github.com/gu-lang233/livehime-plugins/releases/download/spout2-v1.0.0/dsh-spout2-v1.0.0.zip)
- SHA-256 校验值见 Release 说明。

安装步骤：

1. 完全退出 bilibili 直播姬（以及可能占用 `dsh-spout2.dll` 的插件管理器）。
2. 解压发行包，得到 `dsh-spout2/` 目录。把其中的 `plugins` 和 `data` 复制到直播姬版本目录
   （即 `livehime.exe` 所在目录，例如 `D:\bilibili直播姬\livehime\8.17.1.11402`），
   提示同名文件时选择覆盖。
   - 也可以在直播姬插件管理器的「插件管理」页点击「安装插件包...」，选择解压后的
     `dsh-spout2` 目录。
3. 启动直播姬。插件只负责提供 `spout_capture` 源，安装插件本身不会自动往场景里添加源。
4. 用直播姬插件管理器的「属性面板」页选择 `dsh-spout2.dll` → `Spout2 捕获 (spout_capture) [input]`，
   点击「添加到直播姬」即可在当前场景中创建「Spout2 捕获」源；选中已有实例并点击
   「应用到场景」可保存属性。

详细说明见 [`plugins/spout2/docs/usage.md`](plugins/spout2/docs/usage.md)。

`dsh-python` 的安装方式相同：安装 **Python 3.13 x64** 后，把发行包的
`plugins` 和 `data` 复制到直播姬版本目录（或由管理器的「安装插件包...」选择
解压后的 `dsh-python` 目录），在管理器属性面板选择 `dsh-python.dll` →
`Python 脚本 (dsh_python_script) [input]`，点击「添加到直播姬」，再把「脚本文件」
指向 `.py` 文件并「应用到场景」。发行包自带 `examples/hello_script.py` 可快速验证。
详细步骤、Python 探测顺序、脚本入口与限制见
[`plugins/python/docs/usage.md`](plugins/python/docs/usage.md)。

## 仓库结构

```text
livehime-plugins/
  plugins/
    spout2/                       # dsh-spout2 插件
      src/dsh_spout2.cpp
      include/obsconfig.h
      data/locale/*.ini
      docs/usage.md
      docs/images/manager-properties.png
      README.md
      VERSION
    python/                       # dsh-python 插件
      src/dsh_python.cpp          # 源、Python 生命周期与属性页
      src/dsh_frontend_compat.cpp # 直播姬 OBS 前端兼容层（当前场景、UI 线程事件派发）
      generated/                  # SWIG -DENABLE_UI 生成的 obspython 绑定
      include/obsconfig.h
      data/locale/*.ini
      examples/hello_script.py
      docs/usage.md
      README.md
      THIRD_PARTY_NOTICES.md
      VERSION
  third_party/
    obs/libobs/                   # OBS Studio 32.0.4 libobs 接口头文件
    obs-scripting/                # OBS Studio 32.0.4 Python 脚本层（有适配修改）
    w32-pthreads/                 # pthreads-win32 源码（LGPL-2.1）
    spout2/                       # SpoutLibrary 头文件、导入库、64 位 DLL
  scripts/
    build.ps1                     # 构建 dsh-spout2
    build_python.ps1              # 构建 dsh-python 与 SWIG 绑定
    make_obs_lib.ps1              # 从本机直播姬 obs.dll / obs-frontend-api.dll 生成导入库
    package_release.py            # 生成发行 zip
    package_python_release.py      # 生成 dsh-python 发行 zip
  docs/
    plugin-development.md         # 直播姬插件开发与兼容指南
    compatibility.md              # 已验证的版本/插件矩阵
    plugin-registry.md            # 插件模块与类型 ID 登记表
  LICENSE                         # GPL-2.0-only
  LICENSES/                       # 第三方许可证文本
  THIRD_PARTY_NOTICES.md
  CHANGELOG.md
```

## 开发文档

- [直播姬插件开发与兼容指南（v0.1）](docs/plugin-development.md)：宿主适配边界、模块与属性约定、场景写入、构建发行与测试门槛。
- [兼容性矩阵](docs/compatibility.md)：已实测的宿主/插件组合与未验证范围。
- [插件 ID 与模块名登记表](docs/plugin-registry.md)：本仓库模块名、DLL、类型 ID 与冲突说明。

## 从源码构建

环境要求：

- Windows 10/11 x64
- Visual Studio 2022 的 MSVC x64 C++ 工具链（`vcvars64.bat`）
- 本机已安装 bilibili 直播姬（构建脚本需要从其 `obs.dll` 生成 `obs.lib`，并从 `obs-frontend-api.dll` 生成 `obs-frontend-api.lib`）
- Windows PowerShell 5.1 或 PowerShell 7
- 仓库内的 `third_party/obs/libobs`、`third_party/spout2` 已随源码提供

在仓库根目录执行：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
```

脚本会自动查找 `vcvars64.bat`、从注册表定位直播姬，并用 `dumpbin`/`lib.exe`
从 `obs.dll` 导出表生成导入库。如果自动定位失败，可显式指定直播姬版本目录：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1 `
  -LivehimeDir "D:\bilibili直播姬\livehime\8.17.1.11402"
```

首次构建生成 `build\obs\obs.lib`；之后可加 `-SkipDeps` 复用。默认输出：

```text
build\spout2\dsh-spout2.dll
```

生成发行包（需要 Python 3.9+）：

```powershell
python .\scripts\package_release.py --out .\dist\dsh-spout2-v1.0.0.zip
```

`dsh-python` 需要额外安装 **Python 3.13 x64**（含开发头文件与
`libs\python313.lib`），并要求直播姬版本目录中有 `obs-frontend-api.dll`。在仓库根目录执行：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build_python.ps1 `
  -LivehimeDir "D:\bilibili直播姬\livehime\8.17.1.11402"
```

默认输出 `build\python\dsh-python.dll`、`_obspython.pyd` 与 `obspython.py`；
若自动探测不到 Python，可加 `-PythonDir "<Python313 根目录>"`；之后可加
`-SkipDeps` 复用 `build\obs\obs.lib` 与 `build\obs\obs-frontend-api.lib`。
`dsh-python.dll` 使用 `/DELAYLOAD:obs-frontend-api.dll`，并在模块加载时从
`obs.dll` 所在目录预加载该宿主 DLL。生成发行包：

```powershell
python .\scripts\package_python_release.py --out .\dist\dsh-python-v1.1.0.zip
```

## 兼容性与限制

- 实测环境：bilibili 直播姬 **8.17.1.11402**（libobs 32.0.4，64 位，Windows）。
- 插件仅实现 **接收源**，不提供 Spout2 输出或滤镜。
- 不依赖 Qt，也不需要 Qt 运行库；属性编辑需配合直播姬插件管理器。
- OBS 原版 `win-spout.dll` 不能直接放进直播姬（依赖 Qt/OBS 前端且注册相同的
  `spout_capture` ID）；请以 OBS 的 Spout2 输出等发送端输出画面，直播姬侧使用本插件接收。
- `SpoutLibrary.dll` 必须和 `dsh-spout2.dll` 放在同一目录（`plugins\`）。
- `dsh-python` 当前仅支持 **Python 3.13 x64**；脚本以源实例形式运行，每个源一个脚本。
  发行包不含 Python 解释器、标准库或宿主 DLL。v1.1.0 已在真实直播姬 8.17.1.11402 中验证：
  基础加载/属性/默认值/按钮/重载/卸载、脚本 `timer_add` 定时器与 Python 线程、正常退出、
  `obs_frontend_get_current_scene()` 以及 `add_event_callback` 收到一次合成的
  `OBS_FRONTEND_EVENT_FINISHED_LOADING`（在直播姬 UI 线程派发），原 `obs_netease_card.py`
  可自动添加卡片源、关闭后保存并在下次启动复用。
- `dsh-python` 的前端兼容是**有限子集**：直播姬自带的 `obs-frontend-api.dll` 没有设置
  OBS frontend callbacks，插件只补 `get_current_scene` 与初始化事件；不提供 OBS 主窗口菜单/dock、
  完整实时事件、save 回调或推流/录制前端控制。请只在 UI 线程的初始化回调里增删场景项，
  不要在 timer/tick/工作线程直接调用 `obs_scene_add`。属性 helper / `props_host` 预览进程
  不合成前端事件。直播姬未内置 `obs-websocket`，依赖它的脚本（如网易云卡片音量波形）会降级。
  完整已验证项和限制见 [`docs/compatibility.md`](docs/compatibility.md)。
- 直播姬升级到新版本目录后，需要把插件重新安装到新目录；如果宿主 libobs ABI 变化，
  需要用对应版本的 libobs 头文件重新构建。

更多配置、sidecar 规则、排错与卸载说明见
[`plugins/spout2/docs/usage.md`](plugins/spout2/docs/usage.md)。

## 许可证

本项目按 **GPL-2.0-only** 发布（见 [`LICENSE`](LICENSE)）。`dsh-spout2` 的源码改编自
Off World Live 的 `obs-spout2-plugin` 1.9.0（GPL-2.0-only）；OBS Studio 头文件为
GPL-2.0-or-later；`dsh-python` 的 OBS scripting 层来自 OBS Studio 32.0.4
（GPL-2.0-or-later），`w32-pthreads` 为 LGPL-2.1，`obspython` 绑定由 SWIG 4.5.1
生成；Spout2 / SpoutLibrary 为 BSD-2-Clause。完整来源、修改说明与
第三方许可证见 [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) 和
[`LICENSES/`](LICENSES/)。

## 致谢

- [Off World Live obs-spout2-plugin](https://github.com/Off-World-Live/obs-spout2-plugin)：Spout2 采集逻辑来源
- [OBS Studio](https://github.com/obsproject/obs-studio)：libobs 接口、`obs-scripting` Python 层与 `obspython` 绑定来源
- [Spout2 / SpoutLibrary](https://github.com/leadedge/Spout2)：跨程序 GPU 纹理共享
- [bilibili 直播姬插件管理器](https://github.com/gu-lang233/livehime-plugin-manager)：OBS 风格属性面板与场景设置工具

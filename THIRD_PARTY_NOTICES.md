# Third-Party Notices

本项目 `livehime-plugins` 及其中的 `dsh-spout2`、`dsh-python` 插件按 GNU General Public
License v2.0（GPL-2.0-only）发布；完整条款见根目录 `LICENSE`。项目与
bilibili、OBS Project、Off World Live 及 Spout2 作者无隶属关系。

## Off World Live obs-spout2-plugin

`plugins/spout2/src/dsh_spout2.cpp` 的 Spout2 采集逻辑改编自：

- Off World Live `obs-spout2-plugin` 版本 1.9.0
- 上游文件 `source/win-spout-source.cpp`
- 上游项目：https://github.com/Off-World-Live/obs-spout2-plugin
- 许可证：GPL-2.0-only（GNU General Public License version 2）

主要修改：

- 去除依赖 Qt 与 OBS 前端的 output/filter 代码，仅保留并重写直播姬可加载的
  Spout2 接收源；
- 增加直播姬/libobs 32.0.4 下的模块注册信息、本地化属性列表与源默认值；
- 增加 sidecar 配置文件读取、运行时轮询重载与发送端重连逻辑。

仓库与发行包不包含上游项目的二进制文件；`dsh-spout2.dll` 由本仓库源码构建。

## OBS Studio

`third_party/obs/libobs/` 下的 112 个头文件来自 OBS Studio 32.0.4 的
`libobs` 公共接口，用于在编译 `dsh-spout2.dll` 与 `dsh-python` 时声明宿主 API：

- OBS Studio：https://github.com/obsproject/obs-studio
- 版权：Copyright (C) the OBS Project and contributors
- 许可证：GPL-2.0-or-later；本仓库按 GPL-2.0 条款使用这些头文件

`plugins/spout2/include/obsconfig.h` 是本项目提供的最小配置头文件，仅定义
OBS 数据/插件目录名称。

`third_party/obs-scripting/` 来自 OBS Studio 32.0.4 的 `shared/obs-scripting`
（Python 脚本层、`cstrcache`、`obspython/obspython.i`）；`third_party/w32-pthreads/`
来自同一版本的 `deps/w32-pthreads`；
`plugins/python/generated/` 中的 `obspython.py`、`obspython_wrap.c`、
`obspython.h`、`swig/swigpyrun.h` 由 `obspython.i` 通过 SWIG 4.5.1 生成。
这些 OBS 源码/生成物按 GPL-2.0-or-later 使用。本项目的主要修改：

- `obs-scripting-python-import.c`：将动态加载的 Python 上限从 3.12 提高到 3.13，
  补充运行时解析的 Python C API 指针；
- `obs-scripting-python.c`：为 `SCRIPT_DIR` 提供默认值，在导入 `obspython` 前把
  插件自带 `data\plugins\dsh-python\python` 追加到 `sys.path`，使用运行时 API；
- `swig/swigpyrun.h`：将 Python 3.13 新增的直接类型查询分支改为运行时回退；
- `plugins/python/src/stub_frontend.c` 与 `plugins/python/src/dsh_python.cpp`：
  本项目编写的无 UI 存根、直播姬源插件、属性页与脚本生命周期逻辑。

`dsh-python` 的详细第三方声明见 `plugins/python/THIRD_PARTY_NOTICES.md`。

本仓库与发行包不包含 OBS Studio 的可执行文件、`obs.dll` 或任何 OBS 插件。
`scripts/make_obs_lib.ps1` 在构建时从用户本机安装的直播姬 `obs.dll` 生成导入库。

## Spout2 / SpoutLibrary

以下文件来自 Spout2 SDK（作者 Lynn Jarvis），按其 BSD 2-Clause 许可证分发：

- `third_party/spout2/include/SpoutLibrary/SpoutLibrary.h`
- `third_party/spout2/lib/x64/SpoutLibrary.lib`
- `third_party/spout2/bin/x64/SpoutLibrary.dll`
- 发行包中的 `plugins/SpoutLibrary.dll`（未修改的 64 位运行时副本）

版权：Copyright (c) 2016-2023, Lynn Jarvis. All rights reserved.
许可证全文见 `LICENSES/BSD-2-Clause-Spout2.txt`。
上游项目：https://github.com/leadedge/Spout2

## pthreads-win32（w32-pthreads）

`third_party/w32-pthreads/` 来自 OBS Studio 32.0.4 的 `deps/w32-pthreads`，
`dsh-python.dll` 以源码方式静态编译其 `pthread.c` 聚合单元。版权归
pthreads-win32 作者所有；许可证为 LGPL-2.1，全文见
`LICENSES/LGPL-2.1-w32-pthreads.txt` 与源目录的 `COPYING`、`COPYING.LIB`。

## License texts

- `LICENSE`：GNU General Public License v2.0（GPL-2.0-only）
- `LICENSES/BSD-2-Clause-Spout2.txt`：Spout2 / SpoutLibrary 的 BSD 2-Clause 条款
- `LICENSES/LGPL-2.1-w32-pthreads.txt`：pthreads-win32 的 LGPL-2.1 条款

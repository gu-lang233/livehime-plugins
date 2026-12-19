# Third-Party Notices — dsh-python

`dsh-python` 是 `livehime-plugins` 仓库中的一个插件，按 GNU General Public
License v2.0（GPL-2.0-only）发布（见发行包根目录 `LICENSE`）。本项目与
bilibili、OBS Project 及 Python Software Foundation 均无隶属关系。

## OBS Studio 32.0.4 scripting 与 libobs

以下文件来自 OBS Studio 32.0.4（<https://github.com/obsproject/obs-studio>），
版权归 OBS Project 及贡献者所有，按 GPL-2.0-or-later 许可：

- `third_party/obs/libobs/`：libobs 公共接口头文件；
- `third_party/obs-scripting/`：`shared/obs-scripting` 的 Python 脚本层源码、
  `cstrcache` 与 `obspython/obspython.i`；其中 `obs-frontend-api.h` 来自上游
  `frontend/api/obs-frontend-api.h`，`obs-scripting-python-frontend.c` 来自上游
  `shared/obs-scripting/`；
- `plugins/python/generated/obspython_wrap.c`、`obspython.py`、
  `generated/swig/swigpyrun.h`、`generated/obspython.h`：由 `obspython.i`
  使用 SWIG 4.5.1 以 `-DENABLE_UI` 生成的 Python 绑定。生成物包含 OBS 前端
  封装、事件枚举与 `obs_frontend_*` 调用（本项目对 runtime 头做了函数指针适配）。

本项目对 OBS scripting 源码的主要修改：

- `obs-scripting-python-import.c`：动态加载的 Python 版本上限从 3.12 提高到
  3.13；补充运行时解析的 Python C API 指针（`PyType_FromSpec` 等），使插件
  DLL 不在导入时直接依赖 `python313.dll`；
- `obs-scripting-python.c`：增加 `SCRIPT_DIR` 的默认值；在导入 `obspython` 前
  调用 `dsh_python_module_dir_utf8()`，把插件自带的
  `data\plugins\dsh-python\python` 目录插入 `sys.path`；使用运行时解析的
  Python API 完成路径插入；编译时启用 `ENABLE_UI` 并调用真实的
  `add_python_frontend_funcs`；
- `obs-scripting-python-frontend.c`：`obs_frontend_get_current_scene` 包装改为调用
  本项目提供的 `dsh_frontend_get_current_scene()`；事件回调注册/移除改经
  `dsh_frontend_add_event_callback()` / `dsh_frontend_remove_event_callback()`；
  其余 OBS 代码保留；
- `plugins/python/generated/swig/swigpyrun.h`：禁用直接调用 Python 3.13
  新增 C API 的类型查询分支，回退到运行时 `PyImport_AddModule`。

本项目自行编写、按 GPL-2.0-only 发布的文件（不属于 OBS 上游代码，但在运行时
与上述 OBS 代码协作）：

- `plugins/python/src/dsh_python.cpp`：直播姬源插件、配置、Python 查找、
  脚本生命周期、退出计数与属性页逻辑；
- `plugins/python/src/dsh_frontend_compat.cpp`：直播姬前端兼容层——从 libobs
  main canvas/直播姬 `Preferences`/场景集合 JSON 解析当前场景；通过直播姬顶层
  窗口的自定义窗口消息把合成的 `OBS_FRONTEND_EVENT_FINISHED_LOADING` 派发到
  UI 线程；待派发事件取消与退出时恢复原窗口过程。它调用宿主的
  `obs-frontend-api.dll` 导出的数据结构/枚举，但兼容实现和事件调度器均由
  本项目提供，不是 OBS 上游的 frontend API 实现，也不代表直播姬官方前端行为。

发行包不包含 OBS Studio 的可执行文件、`obs.dll`、`obs-frontend-api.dll`、
`python313.dll` 或 OBS 的原生插件 DLL。`scripts/make_obs_lib.ps1` 在构建时从
用户本机直播姬的 `obs.dll` 与 `obs-frontend-api.dll` 导出表分别生成
`build\obs\obs.lib` 与 `build\obs\obs-frontend-api.lib`，仅用于链接；发行包
只包含本仓库构建的 `dsh-python.dll`、SWIG 生成的 `obspython.py` 与编译的
`_obspython.pyd`。

## pthreads-win32（w32-pthreads）

`third_party/w32-pthreads/` 来自 OBS Studio 32.0.4 的 `deps/w32-pthreads`
（pthreads-win32）。`dsh-python.dll` 以源码方式静态编译其 `pthread.c` 聚合单元，
用于 OBS scripting 的线程与信号量封装。

- 版权归 pthreads-win32 各作者所有，详见该目录的 `README`、`COPYING`；
- 许可证：GNU Lesser General Public License version 2.1（LGPL-2.1），
  全文见 `LICENSES/LGPL-2.1-w32-pthreads.txt`；
- 完整对应源码随本仓库一起提供，可按 `scripts/build_python.ps1` 重新编译、替换；
  静态链接的 `dsh-python.dll` 必须随附本声明与许可证文本。

## Python

运行时需要用户自行安装 **Python 3.13（64 位）**；发行包不分发 Python 解释器、
标准库或 `python313.dll`。`_obspython.pyd` 是 OBS `obspython` 绑定的 SWIG
编译产物，链接 `python313.dll`，仅在 Python 运行时加载后由插件导入。

## 许可证文本

- `LICENSE`：GNU General Public License v2.0（GPL-2.0-only）；
- `LICENSES/LGPL-2.1-w32-pthreads.txt`：LGPL-2.1 全文；
- OBS Studio 相关源码文件保留其原有版权与许可证声明，适用 GPL-2.0-or-later；
- 自研的 `dsh_python.cpp`、`dsh_frontend_compat.cpp` 与项目整体适用
  GPL-2.0-only（`LICENSE`）。

# Third-Party Notices — dsh-python

`dsh-python` 是 `livehime-plugins` 仓库中的一个插件，按 GNU General Public
License v2.0（GPL-2.0-only）发布（见发行包根目录 `LICENSE`）。本项目与
bilibili、OBS Project 及 Python Software Foundation 均无隶属关系。

## OBS Studio 32.0.4 scripting 与 libobs

以下文件来自 OBS Studio 32.0.4（<https://github.com/obsproject/obs-studio>），
版权归 OBS Project 及贡献者所有，按 GPL-2.0-or-later 许可：

- `third_party/obs/libobs/`：libobs 公共接口头文件；
- `third_party/obs-scripting/`：`shared/obs-scripting` 的 Python 脚本层源码、
  `cstrcache` 与 `obspython/obspython.i`；
- `plugins/python/generated/obspython_wrap.c`、`obspython.py`、
  `generated/swig/swigpyrun.h`、`generated/obspython.h`：由 `obspython.i`
  使用 SWIG 4.5.1 生成的 Python 绑定（本项目对 runtime 头做了函数指针适配）。

本项目对 OBS scripting 源码的主要修改：

- `obs-scripting-python-import.c`：动态加载的 Python 版本上限从 3.12 提高到
  3.13；补充运行时解析的 Python C API 指针（`PyType_FromSpec` 等），使插件
  DLL 不在导入时直接依赖 `python313.dll`；
- `obs-scripting-python.c`：增加 `SCRIPT_DIR` 的默认值；在导入 `obspython` 前
  调用 `dsh_python_module_dir_utf8()`，把插件自带的 `data\plugins\dsh-python\python`
  目录追加到 `sys.path`；使用运行时解析的 Python API 完成路径插入；省略
  OBS 前端菜单集成；
- `plugins/python/src/stub_frontend.c`：无 UI 环境下的空
  `add_python_frontend_funcs` 存根；
- `plugins/python/src/dsh_python.cpp`：本项目编写的直播姬源插件、配置、
  脚本生命周期与属性页逻辑；
- `plugins/python/generated/swig/swigpyrun.h`：禁用直接调用 Python 3.13
  新增 C API 的类型查询分支，回退到运行时 `PyImport_AddModule`。

发行包不包含 OBS Studio 的可执行文件、`obs.dll`、`python313.dll` 或 OBS 的
原生插件 DLL。`scripts/make_obs_lib.ps1` 在构建时从用户本机直播姬的
`obs.dll` 导出表生成导入库。

## pthreads-win32（w32-pthreads）

`third_party/w32-pthreads/` 来自 OBS Studio 32.0.4 的 `deps/w32-pthreads`
（pthreads-win32）。`dsh-python.dll` 以源码方式静态编译其 `pthread.c` 聚合单元，
用于 OBS scripting 的线程与信号量封装。

- 版权归 pthreads-win32 各作者所有，详见该目录的 `README`、`COPYING`；
- 许可证：GNU Lesser General Public License version 2.1（LGPL-2.1），
  全文见 `LICENSES/LGPL-2.1-w32-pthreads.txt`；
- 完整对应源码随本仓库一起提供，可按 `scripts/build_python.ps1` 重新编译、替换。

## Python

运行时需要用户自行安装 **Python 3.13（64 位）**；发行包不分发 Python 解释器、
标准库或 `python313.dll`。`_obspython.pyd` 是 OBS `obspython` 绑定的 SWIG
编译产物，链接 `python313.dll`，仅在 Python 运行时加载后由插件导入。

## 许可证文本

- `LICENSE`：GNU General Public License v2.0（GPL-2.0-only）；
- `LICENSES/LGPL-2.1-w32-pthreads.txt`：LGPL-2.1 全文；
- OBS Studio 相关源码文件保留其原有版权与许可证声明，适用 GPL-2.0-or-later。

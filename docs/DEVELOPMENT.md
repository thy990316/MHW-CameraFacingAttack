# 开发说明

## 构建环境

- Windows x64。
- PowerShell 5.1 或 PowerShell 7。
- Zig 0.14.1，使用 `zig cc` 的 `x86_64-windows-gnu` 目标。
- 仓库内附的 MinHook 1.3.4 源码。

先从仓库根目录执行。

```powershell
.\scripts\Get-Dependencies.ps1
.\scripts\Build.ps1
.\scripts\Test-Integration.ps1
```

依赖脚本从 Zig 官方站点下载固定版本，解压前校验该发行包的 SHA-256。已下载的官方压缩包也可显式传入。

```powershell
.\scripts\Get-Dependencies.ps1 -ArchivePath 'C:\Downloads\zig-x86_64-windows-0.14.1.zip'
```

仅下载和解压编译器不会为玩家安装本插件。构建完成后，可手动复制 `dist` 内的两个文件，也可运行安装脚本。

```powershell
.\scripts\Install.ps1 -GamePath 'D:\SteamLibrary\steamapps\common\Monster Hunter World'
```

## 代码分工

| 文件 | 职责 |
| --- | --- |
| `src/core.c` / `src/core.h` | INI 配置、按键解析、水平四元数计算与特征扫描 |
| `src/plugin.c` | Windows DLL 入口、原生游戏接口定位、更新挂钩、输入处理和本机通知 |
| `tests/core_tests.c` | 配置、按键、数学与特征扫描测试 |
| `tests/minhook_tests.c` | 真实 x64 函数挂钩、原函数跳板、停用与移除测试 |
| `tests/integration_host.c` | 模拟游戏对象和本机消息过滤的独立宿主 |

## 运行流程

1. DLL 入口创建初始化线程。
2. 确认宿主文件名及 64 位 PE 格式，读取 DLL 旁的配置。
3. 在已加载游戏的可执行节中定位更新函数、本地玩家访问器和本机消息接口。每一项必须唯一命中。
4. 定位 `sPlayer`、`sMhCamera`、`sChat` 与 `sMhMain` 的全局指针，校验 `sMhMain::move` 虚函数槽位后，以原子操作替换该分发表项，并保留原函数调用。
5. 每帧检查开关按键、窗口焦点、配置变更与本地玩家。
6. 在触发条件成立时读取镜头目标方向，计算水平旋转并写入本地角色的旋转字段。
7. 将状态通知提交给游戏的本机消息队列。

当前接口布局依据构建号 421810 的证据。特征唯一命中并不等同于对所有未来版本的兼容性证明。调整游戏适配时，仍需验证函数 ABI、对象布局和实际行为。

## 与其他更新挂钩共存

0.1.2 不再在游戏更新函数开头安装自己的 MinHook 内联跳转。两个独立 MinHook 实例可能同时捕获尚未修改的原始指令，再分别启用跳转，导致最后写入的一方覆盖另一方。

当前版本验证 `sMhMain` 对象的虚函数表第 6 项与特征扫描结果一致，再将该分发表项原子替换为本插件回调。回调随后调用保留的游戏更新函数地址。其他插件在该函数入口安装或卸载内联挂钩，均不会覆盖本插件的虚函数分发表项。

发布 DLL 不再编入 MinHook。测试仍保留 MinHook，使用独立 DLL 模拟其他插件，并验证先加载、后加载和交错初始化顺序。还会核对本插件没有改写更新函数指令，以及原更新函数每帧只调用一次。

## 通知修复

0.1.0 向 `sChat` 提交通知时使用消息组 0。421810 的消息消费逻辑会过滤某些同组连续消息，这会使快速开关产生的后续提示消失。

0.1.1 使用 `UINT32_MAX` 这一原生未分类标记，避开上述分组过滤。修改限于通知参数和日志措辞，攻击朝向逻辑保持不变。消息的排队和动画仍由游戏负责。

项目没有通过发送聊天文本给联机玩家来显示状态。

## 测试边界

`Build.ps1` 默认运行核心测试和 MinHook 测试。`Test-Integration.ps1` 另行构建带 `CFA_TEST_INPUT` 的测试 DLL，并放入模拟宿主目录。

模拟宿主程序命名为 `MonsterHunterWorld.exe`，仅用于覆盖本插件的宿主检查与初始化路径。它是本仓库编译出的测试程序，不包含完整游戏程序或游戏资源。

`CFA_TEST_INPUT` 只在集成测试构建中启用。正常发布 DLL 使用真实的 Windows 输入和前台窗口检查。

集成测试包括以下内容。

- DLL 初始化和接口特征扫描。
- DTI 识别与四个全局对象的定位。
- 游戏更新挂钩与镜头水平转向。
- 开关按键边沿检测及长按行为。
- 模拟聊天分组过滤、快速切换消息和 UTF-8 文本。
- 配置热重载、无效配置拒绝和上一份有效设置保留。

这些测试无需运行真实游戏。发布前仍应检查游戏内的加载、攻击转向和通知显示，并在验证结果中区分自动化覆盖和实机覆盖。

## 打包

```powershell
.\scripts\Package.ps1
```

包的版本读取自 `src/plugin.c` 中的 `CFA_VERSION`。输出位于 `artifacts`，安装文件排列为 `nativePC/plugins`。包内保留 README、更新记录和第三方许可。

为了避免混淆已有发行文件，打包脚本不会覆盖同一输出目录中已存在的同名压缩包。重复验证可以选择新的输出目录。

```powershell
.\scripts\Package.ps1 -OutputDirectory 'build\package-verification'
```

源码仓库保留 `dist/CameraFacingAttack.dll` 便于直接下载。修改插件代码后，应重新构建并确认 DLL、版本号、配置注释和更新记录一致。

## 自动构建

GitHub Actions 在 Windows 上执行依赖获取、构建、集成测试和打包。该流程不安装游戏、不操作玩家存档，也不自动发布正式 Release。

## 第三方资料

参见仓库根目录的 `THIRD_PARTY_NOTICES.md` 和 `licenses`。本机分析数据、调试符号、日志和原始参考 Mod 不属于公开仓库内容。

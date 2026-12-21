# MHW CameraFacingAttack

**让《怪物猎人 世界》的攻击朝向跟随镜头方向。**

CameraFacingAttack 是一个面向 Windows 64 位版《Monster Hunter World》的原生 C 插件，通过 **Stracker’s Loader** 加载。开启后，在按住配置的攻击按键时，角色会转向镜头的水平朝向，方便调整攻击方向。

运行本插件无需安装 SharpPluginLoader 或 .NET。本项目的目的之一，是为希望使用 Stracker’s Loader 原生插件的玩家提供这一功能。

> 当前版本为 **0.1.2**。已核对的游戏构建号为 **421810**。其他游戏版本的兼容性有待验证。
>
> Windows x64 native plugin for Monster Hunter World. While a configured attack key is held, the local player's horizontal facing follows the camera. Loaded by Stracker’s Loader. Default toggle key is F6.

[下载发布包](https://github.com/thy990316/MHW-CameraFacingAttack/releases/latest) · [提交问题](https://github.com/thy990316/MHW-CameraFacingAttack/issues) · [更新记录](CHANGELOG.md) · [开发说明](docs/DEVELOPMENT.md)

## 功能

- 按住攻击按键时，将本地角色的水平朝向对齐镜头。
- 默认进入游戏后启用，使用 **F6** 随时开启或关闭。
- 可自定义开关快捷键，包括 `CTRL+F6` 等组合键。
- 可配置触发转向的鼠标键、键盘键或鼠标侧键。
- 开启和关闭时，在游戏聊天框内显示本机系统提示。
- 可修改提示文字，也可关闭提示。
- 配置文件支持热重载，保存后约一秒生效。
- 自动校验关键游戏函数特征。缺失或出现多处命中时，不安装功能挂钩，并将原因记录到日志。

### 转向的具体行为

插件读取镜头朝向，将它投影到水平面，然后修改本地角色的朝向。镜头的俯仰角不会让角色向上或向下倾斜。

转向的触发条件是**配置的实体攻击按键正在被按住**。默认检测鼠标左键和右键。松开这些按键后，插件停止这一轮转向，即使先前触发的动作动画仍在播放。

未按住触发按键时，插件不持续锁定角色朝向。动作本身的表现仍受游戏和其他动作类 Mod 影响。

## 前置依赖

| 项目 | 说明 |
| --- | --- |
| Windows 64 位环境 | 发布的 DLL 为 x86-64，面向 Windows PC 版游戏 |
| 《Monster Hunter World》 | 当前已核对构建号 `421810`，可在游戏窗口标题中查看构建号 |
| [Stracker’s Loader](https://www.nexusmods.com/monsterhunterworld/mods/1982) | 必需，用于加载 `nativePC\plugins` 里的原生 DLL。请按照其官方页面安装适合当前游戏版本的加载器及其自身前置 |

本插件的发布包只包含 CameraFacingAttack 及其说明和许可文件，不包含游戏、Stracker’s Loader 或其他 Mod。

- 如果现有环境已经可以通过 Stracker’s Loader 正常加载原生 DLL 插件，通常只需添加本插件的两个文件。
- 本插件运行时无需 SharpPluginLoader、.NET SDK、.NET Desktop Runtime、Zig 或 Visual Studio。
- Zig 是源码构建依赖。MinHook 用于模拟其他插件挂钩的兼容性测试，0.1.2 的发布 DLL 不依赖 MinHook。
- 若 Stracker’s Loader 自身提示缺少运行库，请按照它的官方安装说明处理。仅添加本插件无法修复加载器本身的启动问题。

## 安装

### 推荐方式

1. 完全退出游戏。
2. 确认 Stracker’s Loader 已安装并能正常工作。
3. 打开 [Releases 下载页](https://github.com/thy990316/MHW-CameraFacingAttack/releases/latest)，下载 `MHW-CameraFacingAttack-v0.1.2.zip`。
4. 解压，将压缩包内的 `nativePC` 文件夹合并到**包含 `MonsterHunterWorld.exe` 的游戏根目录**。
5. 启动游戏，进入存档。默认状态为开启，聊天框会显示一次启动状态提示。

安装后的关键目录如下。

```text
Monster Hunter World/
├── MonsterHunterWorld.exe
├── ... Stracker's Loader 所需文件 ...
└── nativePC/
    └── plugins/
        ├── CameraFacingAttack.dll
        └── CameraFacingAttack.ini
```

**请将 DLL 放在 `nativePC\plugins` 的这一层。** 文件不要放进 `CSharp` 子目录，也不要直接放到游戏根目录。

GitHub 自动生成的 `Source code (zip)` 是源码下载。需要直接安装时，请选择名称以 `MHW-CameraFacingAttack-v` 开头的发布附件。

### 已经下载了整个仓库

仓库的 `dist` 目录也提供预编译 DLL 与示例配置。将其中这两个文件复制到游戏的 `nativePC\plugins` 目录即可。

### 使用安装脚本

从源码仓库操作时，可以显式指定游戏目录。

```powershell
.\scripts\Install.ps1 -GamePath 'D:\SteamLibrary\steamapps\common\Monster Hunter World'
```

请按实际情况修改路径。脚本会保留已有配置，并为被替换的本插件 DLL 留下带时间戳的备份。它不安装或修改 Stracker’s Loader。

## 使用方法

1. 进入游戏并载入角色。
2. 转动镜头，让屏幕面向希望攻击的方向。
3. 按住鼠标左键或右键发动攻击，角色朝向会跟随镜头的水平朝向。
4. 按 **F6** 关闭，再按一次 F6 重新开启。

默认提示文字如下。

```text
[CameraFacingAttack] 已开启
[CameraFacingAttack] 已关闭
```

提示使用游戏自己的本机聊天框显示接口，插件没有调用向队友发送聊天文本的接口。消息的排队、动画和消失时间由游戏控制。

0.1.1 已调整通知分组，修复快速切换时后续提示可能被游戏重复过滤的问题。0.1.2 改用游戏虚函数分发表接入更新，修复与同样挂钩更新函数的插件并用时出现的初始化竞态。切换功能状态会立即生效，提示可能随游戏的消息队列稍后显示。

## 配置文件

配置文件与 DLL 位于同一目录。

```text
nativePC\plugins\CameraFacingAttack.ini
```

建议使用记事本等编辑器，以 **UTF-8** 编码保存。程序也支持带 BOM 的 UTF-8 和 UTF-16LE。缺少配置时，插件会尝试自动创建默认文件。

完整示例如下。

```ini
[CameraFacingAttack]
EnabledOnStartup=1
ToggleKey=F6
AttackKeys=LMB,RMB
IgnoreWhenCursorVisible=1
Notifications=1
NotifyOnLoad=1
EnabledMessage=[CameraFacingAttack] 已开启
DisabledMessage=[CameraFacingAttack] 已关闭
```

### 参数说明

| 参数 | 默认值 | 用途 |
| --- | --- | --- |
| `EnabledOnStartup` | `1` | 每次启动游戏时的初始状态，`1` 为开启，`0` 为关闭。修改此项不会立即切换当前运行中的状态 |
| `ToggleKey` | `F6` | 切换开关的按键或组合键，每次按下切换一次，长按不连续切换 |
| `AttackKeys` | `LMB,RMB` | 按住其中任意一键时触发转向，使用英文逗号分隔，最多 16 个实体按键 |
| `IgnoreWhenCursorVisible` | `1` | Windows 鼠标光标可见时暂停转向，减少菜单点击造成的误操作 |
| `Notifications` | `1` | 是否显示本插件的聊天框状态提示 |
| `NotifyOnLoad` | `1` | 载入角色、相关对象可用后，是否显示一次初始状态提示 |
| `EnabledMessage` | `[CameraFacingAttack] 已开启` | 开启时的提示文字 |
| `DisabledMessage` | `[CameraFacingAttack] 已关闭` | 关闭时的提示文字 |

布尔参数可以使用 `1` / `0`，也支持 `true` / `false` 或 `yes` / `no`。参数名称和按键名称不区分大小写。配置项与取值请分开写在每一行，不支持在取值后面追加行内注释。

`ToggleKey`、`AttackKeys`、通知文字等配置保存后，会在游戏的更新循环中约一秒内重载。切回游戏后即可使用新配置。修改无效时会记录原因，并保留上一份有效配置。

### 修改开关快捷键

例如，使用 G 键。

```ini
ToggleKey=G
```

使用鼠标侧键。

```ini
ToggleKey=XBUTTON1
```

使用组合键。

```ini
ToggleKey=CTRL+F8
```

```ini
ToggleKey=ALT+SHIFT+K
```

组合键中的修饰键写在前，主键写在最后。修饰键支持 `CTRL`、`ALT`、`SHIFT`。配置 `F6` 时，请单独按 F6，额外按住 Ctrl、Alt 或 Shift 会使组合不匹配。

### 支持的按键名称

| 类别 | 可用名称 |
| --- | --- |
| 字母与数字 | `A`–`Z`、`0`–`9` |
| 功能键 | `F1`–`F24` |
| 鼠标 | `LMB`、`RMB`、`MMB`、`XBUTTON1`、`XBUTTON2`，侧键也可写为 `MOUSE4`、`MOUSE5` |
| 常用按键 | `SPACE`、`TAB`、`ENTER`、`BACKSPACE`、`ESC`、`CAPSLOCK` |
| 方向与导航 | `LEFT`、`RIGHT`、`UP`、`DOWN`、`HOME`、`END`、`PAGEUP`、`PAGEDOWN`、`INSERT`、`DELETE` |
| 独立修饰键 | `CTRL`、`ALT`、`SHIFT`、`LCTRL`、`RCTRL`、`LALT`、`RALT`、`LSHIFT`、`RSHIFT` |
| 小键盘数字 | `NUMPAD0`–`NUMPAD9` |
| 其他 | `NUMLOCK`、`SCROLLLOCK`、`PAUSE`、`PRINTSCREEN`、`PLUS`、`MINUS` |
| Windows Virtual-Key 代码 | 十六进制形式，例如 `0x75` 表示 F6 |

### 修改攻击触发键

如果把游戏的攻击键改成了 V 和 B，可以同步设置。

```ini
AttackKeys=V,B
```

保留鼠标键并追加 V 键。

```ini
AttackKeys=LMB,RMB,V
```

`AttackKeys` 的每一项只能是单个实体按键。组合键语法仅用于 `ToggleKey`。插件不会自动读取游戏的键位设置，也不检测某次按键最终是否成功发动了攻击。

### 修改或关闭提示

```ini
Notifications=1
EnabledMessage=[CameraFacingAttack] ON
DisabledMessage=[CameraFacingAttack] OFF
```

关闭所有本插件提示。

```ini
Notifications=0
```

仅关闭载入后的初始提示，保留切换提示。

```ini
Notifications=1
NotifyOnLoad=0
```

提示文字建议简短，较长内容可能被游戏截断。若当前游戏字体无法显示自定义字符，可以先用 `ON` / `OFF` 测试。

## 兼容性与已知限制

- **游戏构建号**。已在 `421810` 上定位和验证关键接口。特征扫描可以减少对固定地址的依赖，但无法保证将来的游戏更新仍然兼容。
- **武器与动作**。基础功能已经过实机验证，尚未对全部武器、每一种派生动作和其他动作 Mod 的组合进行完整测试。
- **键鼠输入**。当前版本直接检测 Windows 键盘、鼠标实体按键。原生手柄按钮尚未实现。通过 Steam Input 映射成键鼠的组合也尚未完整验证。
- **窗口焦点**。游戏不在前台时，不响应开关快捷键或转向。切回游戏后恢复处理。
- **菜单与聊天输入**。可见鼠标光标检查只能减少部分误触，插件没有完整识别全部游戏菜单和聊天输入状态。尽量使用不会在正常输入时碰到的开关按键。
- **其他 Mod**。0.1.2 使用 `sMhMain` 虚函数分发表接入，保留游戏更新函数入口处由其他插件安装的内联挂钩。已针对加载顺序和交错初始化进行回归测试，但这不保证与所有 Mod 兼容。修改同一虚函数分发表或角色朝向的插件仍可能互相影响。
- **参考插件**。如果安装了提供同样功能的 `ModFocusMHW`，建议停用其中一个，避免两个插件同时修改角色朝向。其他功能的 Mod 可按各自需要保留。
- **联机环境**。尚未完成联机兼容性测试，建议先在训练场或单人环境验证。状态提示只在本机显示，角色朝向仍由游戏按照自身规则处理和同步。
- **游戏运行中的更新**。替换磁盘上的 DLL 后，旧版仍可能留在游戏进程中。请完整退出并重新启动游戏。

## 更新与卸载

### 更新

1. 退出游戏。
2. 用新版本的 `CameraFacingAttack.dll` 替换原文件。
3. 想保留自定义按键和提示时，保留现有的 `CameraFacingAttack.ini`。
4. 查看更新记录，确认新版本是否新增配置项，再重新启动游戏。

### 卸载

退出游戏后，移除 `nativePC\plugins\CameraFacingAttack.dll` 即可停用本插件。

`CameraFacingAttack.ini` 和 `CameraFacingAttack.log` 可以一并移除，也可以保留供以后使用。卸载本插件无需删除其他 Mod 或加载器。

若使用安装脚本更新，可能留下以 `.backup-日期时间` 结尾的旧版 DLL 文件。这类备份用于回退，可以在确认新版本正常、退出游戏后自行删除。

## 常见问题

### 按 F6 没反应，也没有任何提示

- 确认游戏在前台，且当前快捷键配置确实为 `F6`。
- 确认 DLL 安装在 `nativePC\plugins`，并已重新启动游戏。
- 确认 Stracker’s Loader 可以加载其他原生插件。
- 查看同目录是否生成了 `CameraFacingAttack.log`。若没有日志，插件可能尚未被加载，也可能是该目录无法写入。

### 开启有提示，但角色没有跟随镜头

- 按住配置的攻击键进行测试，单纯转动镜头不会持续锁定角色。
- 如果改过游戏按键，同步修改 `AttackKeys`。
- 如果游戏过程中始终显示鼠标光标，尝试将 `IgnoreWhenCursorVisible=0`。设为 0 后，菜单中的相关按键也可能触发转向。
- 检查其他朝向或动作类 Mod 是否覆盖了结果。

### 快速切换后，只看到之前的提示

- 确认已安装 0.1.1 或后续版本，并已完整重启游戏。
- 状态提示经过游戏消息队列，可能需要等待游戏显示。
- 如果持续缺失，请附上插件版本、复现步骤，以及日志中的开关与通知记录。

### 修改配置后没有生效

- 确认编辑的是 DLL 旁边的 `.ini`，文件没有被保存成 `.ini.txt`。
- 确认保留 `[CameraFacingAttack]` 节名，并使用英文的 `=`、`,` 和 `+`。
- 建议使用 UTF-8 保存，不要在取值后追加注释。
- 查看日志中是否出现 `Configuration rejected`。无效配置会被拒绝，当前设置继续使用上一份有效值。
- `EnabledOnStartup` 只决定下一次启动时的初始状态。

### 日志提示函数缺失或出现多处命中

若出现 `Required signatures are missing or ambiguous`，插件不会安装功能挂钩。请在 Issues 中提供游戏构建号、插件版本和相关日志片段，等待适配。

### 更新后仍出现旧版行为

在任务管理器中确认游戏已经完全退出，再重新启动。检查是否在多个目录安装了同一插件，或同时启用了功能相近的插件。

## 日志与反馈

日志位于 DLL 旁边。

```text
nativePC\plugins\CameraFacingAttack.log
```

它包含插件版本、配置加载结果、函数定位情况、开关操作和通知提交记录。日志中的 `Local notification submitted` 表示消息已经提交给游戏，实际显示时间由游戏决定。

遇到问题可在 [Issues](https://github.com/thy990316/MHW-CameraFacingAttack/issues) 中提供以下信息。

- 插件版本与游戏构建号。
- 使用的武器，以及能稳定复现的操作步骤。
- 相关配置项和日志片段。
- 可能相关的动作、朝向或输入类 Mod。

公开日志前，请检查并移除不希望公开的用户名、本机路径等个人信息。

## 从源码编译

需要 Windows x64、PowerShell，以及固定版本的 Zig **0.14.1**。仓库已附 MinHook **1.3.4** 源码，无需安装 Visual Studio 或 .NET。

```powershell
git clone https://github.com/thy990316/MHW-CameraFacingAttack.git
Set-Location MHW-CameraFacingAttack

# 从 Zig 官方站点下载编译器，并校验固定的 SHA-256
.\scripts\Get-Dependencies.ps1

# 编译插件，并运行核心测试与 MinHook 挂钩测试
.\scripts\Build.ps1

# 在独立的模拟宿主中运行插件集成测试，无需启动真实游戏
.\scripts\Test-Integration.ps1

# 生成按游戏目录排列的安装压缩包和校验文件
.\scripts\Package.ps1
```

如果 PowerShell 因执行策略阻止脚本，可在确认脚本来源后，仅对本次进程运行指定脚本。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\Get-Dependencies.ps1
```

这条命令不会修改系统级的执行策略。也可以直接在已允许运行本地脚本的开发环境中操作。

产物如下。

```text
dist/CameraFacingAttack.dll
artifacts/MHW-CameraFacingAttack-v0.1.2.zip
artifacts/MHW-CameraFacingAttack-v0.1.2.sha256
```

0.1.2 在本地通过了 1,888 项核心检查、MinHook x64 挂钩测试，以及四种加载顺序的 910 项集成检查。集成测试覆盖快速开关、通知参数、配置重载与错误恢复等行为，不能替代所有游戏内场景的实机测试。

更多实现、验证和发布细节见 [开发说明](docs/DEVELOPMENT.md)。

## 仓库结构

```text
src/                        插件与核心逻辑
tests/                      核心、挂钩和模拟宿主集成测试
scripts/                    下载依赖、构建、测试、安装和打包脚本
dist/                       预编译 DLL 与示例配置
third_party/minhook-1.3.4/   MinHook 源码及原始许可
licenses/                   随成品分发的第三方许可
docs/                       开发说明
.github/workflows/          Windows 自动构建与测试
```

编译工具、本机游戏文件、日志、内存分析片段、旧版备份和调试符号不包含在公开源码或安装包中。

## 致谢与许可

- [Focus Mode for MH World](https://www.nexusmods.com/monsterhunterworld/mods/8429)，作者 **KhogaFTW**。本项目的功能参考。
- [SharpPluginLoader](https://github.com/Fexty12573/SharpPluginLoader)，作者 **Fexty**。公开的游戏结构、函数签名和消息接口资料为实现提供了参考。相关 MIT 许可已保留。
- [MinHook](https://github.com/TsudaKageyu/minhook)，作者 **Tsuda Kageyu** 及其贡献者。用于兼容性测试中的独立内联挂钩，相关 BSD 许可及 HDE 声明已保留。
- [Stracker’s Loader](https://www.nexusmods.com/monsterhunterworld/mods/1982)。用于加载本插件。

详见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) 和 [licenses](licenses/)。

本项目自有代码的许可协议尚未指定。第三方代码继续遵循各自附带的许可。

本项目为玩家制作的非官方 Mod，与 CAPCOM 无隶属关系。

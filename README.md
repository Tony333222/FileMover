# FileMover（文件批量复制/移动工具）

基于纯 C 语言 + Win32 API 实现的 Windows 桌面小工具，用于按文件名列表批量复制/移动文件。

## 特点

- **零依赖**：仅使用系统自带库（user32、gdi32、shell32 等），静态编译后单文件即可运行，不需要 VC 运行时
- **体积极小**：编译产物约 100–200 KB
- **编码自适应**：导入的文件名列表自动识别 UTF-8、UTF-16（含 BOM/无 BOM，大小端）、GBK/ANSI 编码
- **操作简单**：原生 Windows 文件夹选择对话框，进度条 + 实时日志
- **可控**：支持暂停、中途停止，完成后汇报成功/失败/跳过数量

## 功能

### 标签页 1：按列表批量处理

| 功能 | 说明 |
|------|------|
| 选择源文件夹 | 原生文件夹选择对话框 |
| 选择目标文件夹 | 原生文件夹选择对话框，不存在时自动创建 |
| 导入文件名列表 | 支持 .txt，每行一个文件名 |
| 文件名筛选 | 勾选后只处理列表中的文件 |
| 复制 / 移动 | 单选按钮切换 |
| 包含子文件夹 | 可选递归处理 |
| 执行 / 暂停 / 停止 | 后台线程执行，不卡界面 |
| 实时进度 | 进度条 + 百分比 |
| 操作日志 | 滚动日志区，逐条显示结果 |

### 标签页 2：简化模式

导入文件列表 → 选择目标文件夹 → 一键开始，同样支持复制/移动切换、暂停/停止、进度与日志。

## 目录结构

```
FileMover/
├── README.md                 # 本文件
├── build_x64.bat             # x64 一键编译脚本（VS）
├── FileMoverC/
│   ├── src/main.c            # 全部源码（约 1600 行，单文件）
│   ├── resource.rc           # 资源脚本（图标 + 字符串表）
│   ├── resource.h            # 资源 ID 定义
│   ├── strings.rc            # 字符串资源
│   ├── icon.ico              # 程序图标
│   ├── build_c.bat           # MSVC 编译脚本（x64）
│   ├── build_x86.bat         # MSVC 编译脚本（x86）
│   ├── FileMover.exe         # 已编译好的成品（可直接使用）
│   └── README.md             # C 版本编译说明
└── main.obj                  # 编译中间产物
```

## 使用方法

直接运行编译好的可执行文件：

```
FileMoverC\FileMover.exe
```

典型流程：

1. 选择源文件夹
2. 选择目标文件夹
3. （可选）导入文件名列表并勾选筛选
4. 选择「复制」或「移动」
5. 点击「执行」，等待完成或中途暂停/停止

## 编译

### 环境要求

- Windows 7/8/10/11
- C 编译器二选一：
  - **Visual Studio**（推荐）：安装时勾选「C++ 桌面开发」，使用 "x64 Native Tools Command Prompt for VS"
  - **MinGW-w64**（MSYS2 UCRT64 环境）：`pacman -S mingw-w64-ucrt-x86_64-gcc`

### 一键脚本

```bat
cd FileMoverC
build_c.bat      :: x64
build_x86.bat    :: x86
```

> 注意：脚本内有 `vcvarsall.bat` 的路径，如果 VS 安装位置不同需要自行调整。

### 手动编译

MSVC：

```bat
rc /n resource.rc
cl /O2 /MT /W0 /Fe:FileMover.exe src\main.c resource.res /link user32.lib gdi32.lib comdlg32.lib shell32.lib ole32.lib shlwapi.lib
```

MinGW GCC：

```bash
gcc -O2 -static -o FileMover.exe src/main.c -mwindows -lcomdlg32 -lshell32 -lole32
```

编译成功后生成单一 `FileMover.exe`，无需任何 DLL 或运行时。

## 技术细节

- 单文件实现（`src/main.c`），纯 Win32 API，无第三方依赖
- 后台线程执行文件操作，UI 保持响应
- 文件名编码检测：通过 BOM 判定 UTF-16/UTF-8，无 BOM 时回退到系统 ANSI（中文环境为 GBK）
- 文件列表最多支持 10000 条文件名
- `/MT` 静态链接 CRT，产物独立

## License

TBD

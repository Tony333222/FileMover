# FileMover C 语言版本

纯 C 语言 + Win32 API 实现的文件批量复制/移动工具。

## 编译说明

### 环境要求

- Windows 7/8/10/11
- C 编译器 (MSVC 或 MinGW GCC) 二选一

### 编译器安装

#### 方案一: Visual Studio (推荐)

1. 下载 Visual Studio Community
   https://visualstudio.microsoft.com/downloads/

2. 安装时勾选 "C++ 桌面开发"

3. 安装完成后在开始菜单找到 "x64 Native Tools Command Prompt for VS"

4. 在命令行中运行 `build.bat`

#### 方案二: MinGW-w64

1. 下载 MSYS2
   https://www.msys2.org/

2. 安装完成后打开 "MSYS2 UCRT64"

3. 运行: `pacman -S mingw-w64-ucrt-x86_64-gcc`

4. 添加到 PATH: `export PATH="/ucrt64/bin:$PATH"`

5. 在 MSYS2 终端中运行 `build.bat`

### 编译

双击运行 `build.bat` 或在命令行中执行:

```bash
cd FileMoverC
build.bat
```

## 功能特性

| 功能 | 说明 |
|------|------|
| ✅ 选择源文件夹 | 原生 Windows 文件夹选择对话框 |
| ✅ 选择目标文件夹 | 原生 Windows 文件夹选择对话框 |
| ✅ 导入文件名列表 | 支持 .txt，每行一个文件名 |
| ✅ 文件名筛选 | 勾选启用后只处理列表中的文件 |
| ✅ 复制/移动切换 | 单选按钮切换 |
| ✅ 实时进度 | 进度条 + 百分比显示 |
| ✅ 操作日志 | 滚动日志区域 |
| ✅ 取消操作 | 支持中途取消 |
| ✅ 极小体积 | 编译后约 100-200KB |
| ✅ 独立运行 | 无需任何运行时依赖 |

## 技术细节

- 纯 Win32 API 实现
- 无外部依赖 (仅需系统库)
- 支持 Unicode 文件名
- 多线程文件操作 (后台线程)
- 静态链接 (可选)

## 编译选项

### MSVC 编译参数
```batch
cl /O2 /MT /W0 /Fe:FileMover.exe src\main.c /link comctl32.lib shell32.lib ole32.lib
```

### MinGW GCC 编译参数
```bash
gcc -O2 -static -o FileMover.exe src/main.c -mwindows -lcomdlg32 -lshell32 -lole32
```

## 输出

编译成功后生成单一可执行文件 `FileMover.exe`，无需任何 DLL 或运行时。

# SF32_RIVE

`SF32_RIVE` 是一个基于 SF32 平台的 LVGL v8 + Rive 动画演示工程，使用 ThorVG 作为渲染桥接。

这个工程主要用于在 SF32 设备上验证和演示以下内容：

- 加载并显示 `.riv` 动画资源
- 在 LVGL 工程中集成 Rive 播放能力
- 使用 SF32 本地适配能力，例如 PSRAM 内存分配
- 在真实硬件上测试自定义 Rive 资源

## 工程结构

- `project/`
  板级构建配置与生成的编译输出
- `src/`
  SF32 demo 源码、LVGL 集成代码、Rive 资源加载代码，以及本地适配逻辑
- `rive-thorvg/`
  依赖子模块,使用`git clone --recurse-submodules` 下载
## 第三方依赖说明

本工程包含一份经过本地修改的第三方仓库副本：

- 上游仓库：`https://github.com/xseignard/rive-thorvg`

## 本地适配内容

当前附带的 `rive-thorvg` 主要包含以下 SF32 相关调整：

- 针对当前工具链环境所做的编译修正
- 为 Rive / ThorVG 运行时增加 PSRAM 分配支持
- 与 LVGL 的适配接入
- 为 SF32 平台调试过程加入的本地渲染与内存处理修改

## 编译

`project/` 目录下可以针对不同板卡进行构建，使用 `scons` 指定目标板即可。

❗注意：当前SDK需2.4.4版本！
   
例如：

- `scons --board=sf32lb52_osptek_hcpu`

构建输出会生成在 `project/` 下对应的 build 目录中。

## 烧录

编译完成后，可使用对应 build 目录下生成的下载脚本进行烧录。

例如：

- `download.bat`
- `uart_download.bat`

具体可用脚本取决于目标板卡和下载方式。

## 参考资料

- SiFli SDK 快速入门文档：
  `https://docs.sifli.com/projects/sdk/latest/sf32lb52x/quickstart/index.html`

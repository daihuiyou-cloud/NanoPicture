# NanoPicture

基于 Qt5 Widgets 和 CMake 的图片压缩工具，界面参考截图实现了左右对比预览、压缩质量滑块、体积统计、拖拽导入和保存到指定目录。

## 功能

- 双击预览区或拖入图片导入文件
- 使用滑块实时调整 JPG 压缩质量
- 左右分屏对比原图与压缩后效果
- 显示原始大小、压缩后大小、减少大小和减少比例
- 保存为 `*_compressed.jpg`

## 构建

```powershell
cmake -S . -B build-win32 -A Win32
cmake --build build-win32 --config Release
```

如果本机安装的是 64 位 Qt，请去掉 `-A Win32` 或改成匹配本机 Qt 的平台参数。

生成的程序位于：

```text
build-win32/Release/NanoPicture.exe
```

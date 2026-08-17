# prismlauncher-ui-preview UI 知识库

## 目标

这是 PrismLauncher 主界面的独立 UI 预览项目。

只保留：

- `ui/MainWindow.ui`
- `ui/widgets/WideBar.{h,cpp}`
- 静态占位内容
- Widget Inspector（对象树 / `objectName` 选择器）

不包含任何启动器业务逻辑。

## 运行方式

```bash
nix develop
cmake --preset ninja
cmake --build --preset ninja
./build/prismlauncher-ui-preview
```

## Inspector

- `Ctrl+Shift+I` 切换 Inspector
- `Ctrl+Shift+C` 进入拾取模式
- 树中显示 `class` / `objectName`

## 后续扩展

如果要继续拆分别的页面，建议按这个顺序：

1. 先把主窗口保持稳定
2. 再逐个加入 `.ui` 对话框/页面
3. 所有功能保持为纯展示，不接业务代码

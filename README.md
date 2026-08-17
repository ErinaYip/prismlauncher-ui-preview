# prismlauncher-ui-preview

Standalone Qt Widgets preview for the PrismLauncher UI shell.

Derived from PrismLauncher UI assets and kept under the same GPL-3.0-only license.

It keeps only the visual layer:

- `MainWindow.ui`
- `WideBar` custom toolbar widget
- static placeholder content
- widget inspector / object-name picker

No launcher logic is included.

## Build

### With CMake

```bash
cmake --preset ninja
cmake --build --preset ninja
./build/prismlauncher-ui-preview
```

### With Nix

```bash
nix develop
cmake --preset ninja
cmake --build --preset ninja
./build/prismlauncher-ui-preview
```

## Inspector shortcuts

- `Ctrl+Shift+I` toggle Inspector
- `Ctrl+Shift+C` pick a widget on screen

The tree shows `class` and `objectName`, which is the Qt equivalent of an HTML `id`.

## Troubleshooting

- If CMake says the generator changed, remove `build/` and run the preset again.

Publishing notes: see `docs/PUBLISHING.md`.

# Windows Deployment Instructions

## Prerequisites

- **Qt 6.10.3** installed with **MinGW 64-bit** kit
- Windows 10/11 (64-bit)

## Quick Start

### Option 1: Automated (Recommended)

1. **Pull latest code** from GitHub:
   ```
   git pull origin main
   ```

2. **Run the deployment script:**
   - Double-click `deploy-windows.bat`
   - OR run from Qt Command Prompt:
     ```
     deploy-windows.bat
     ```

3. **Wait for completion** (typically 1-2 minutes)

4. **Test the deployed executable:**
   ```
   cd release
   ShortestRouteDeliveryOptimizer.exe
   ```

### Option 2: Manual (Qt Command Prompt)

1. **Open Qt Command Prompt:**
   - Start Menu → "Qt 6.10.3 (MinGW 64-bit)" → "Qt 6.10.3 (MinGW 64-bit) Command Prompt"

2. **Navigate to project:**
   ```
   cd C:\path\to\Metro-Route-Optimizer-main
   ```

3. **Clean and configure:**
   ```
   mingw32-make clean
   qmake DeliveryOptimizer.pro -spec win32-g++ CONFIG+=release
   ```

4. **Build:**
   ```
   mingw32-make -j4
   ```

5. **Deploy:**
   ```
   windeployqt --release --no-translations --no-angle-sw-rasterizer ^
       --no-pch --no-system-d3d-compiler release\DeliveryOptimizer.exe
   ```

6. **Rename:**
   ```
   ren release\DeliveryOptimizer.exe ShortestRouteDeliveryOptimizer.exe
   ```

7. **Test:**
   ```
   cd release
   ShortestRouteDeliveryOptimizer.exe
   ```

## Verification Checklist

After deployment, verify the following:

- [ ] Window opens (1400×900 minimum size)
- [ ] Graph renders: 22 nodes visible
- [ ] 8 delivery point checkboxes selectable
- [ ] "Optimize Routes" button works
- [ ] Auto-switches to Results tab
- [ ] Dijkstra visualization plays (Play/Pause/Step/Restart)
- [ ] Speed control changes playback timing
- [ ] Final results display with routes and times
- [ ] Clean Optimize map shows final routes
- [ ] No missing-DLL errors
- [ ] Application runs without Qt Creator

## Deployment Folder Structure

After running the script, the `release/` folder contains:

```
release/
├── ShortestRouteDeliveryOptimizer.exe
├── Qt6Core.dll
├── Qt6Gui.dll
├── Qt6Widgets.dll
├── Qt6Network.dll
├── platforms/
│   └── qwindows.dll
├── imageformats/
│   ├── qgif.dll
│   ├── qicns.dll
│   ├── qico.dll
│   ├── qjpeg.dll
│   └── ... (other image plugins)
├── styles/
│   └── qwindowsvistastyle.dll
├── resources/
│   └── qt_gui_resources.rcc
└── (other runtime DLLs)
```

## Distribution

The `release/` folder is completely portable. You can:

1. **Zip the folder:**
   ```
   powershell -Command "Compress-Archive -Path 'release\*' -DestinationPath 'ShortestRouteDeliveryOptimizer-Windows.zip'"
   ```

2. **Copy to USB drive**

3. **Share on network**

**No Qt installation required on target machine.**

## Troubleshooting

### "qmake not found"
- Ensure you're using the correct Qt Command Prompt
- Or set `QT_DIR` environment variable: `set QT_DIR=C:\Qt\6.10.3\mingw_64`

### "windeployqt not found"
- Use the same Qt Command Prompt where qmake was installed
- Check `C:\Qt\6.10.3\mingw_64\bin\windeployqt.exe`

### "Missing DLL" errors
- Run `windeployqt` again with the executable path
- Check Event Viewer for specific missing DLL names

### Build fails
- Ensure MinGW is in PATH: `C:\Qt\Tools\mingw1120_64\bin`
- Try cleaning first: `mingw32-make clean`

## Files

| File | Purpose |
|------|---------|
| `deploy-windows.bat` | Automated deployment script |
| `DEPLOY-WINDOWS.md` | This file |
| `release/` | Deployment folder (after script runs) |
| `ShortestRouteDeliveryOptimizer-Windows.zip` | Packaged distribution (after script runs) |

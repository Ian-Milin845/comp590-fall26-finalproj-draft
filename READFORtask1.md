# Debian VM on aarch64; You should be able to execute everything from top to bottom

```bash
uname -m && g++ --version | head -n 1
sudo apt-get purge -y cmake
```

```bash
wget https://github.com/Kitware/CMake/releases/download/v4.4.5/cmake-4.4.5-linux-aarch64.sh
```

```bash
chmod +x cmake-4.4.5-linux-aarch64.sh
sudo ./cmake-4.4.5-linux-aarch64.sh --skip-license --prefix=/usr/local/ --exclude-subdir
rm cmake-4.4.5-linux-aarch64.sh
```

---

[LibreSprite/INSTALL.md#get-the-source-code](https://github.com/LibreSprite/LibreSprite/blob/5f8c7ed908245d0663bb2715f1730d76273c032e/INSTALL.md#get-the-source-code):

```bash
git clone --recursive https://github.com/LibreSprite/LibreSprite
```

[LibreSprite/INSTALL.md#linux-dependencies](https://github.com/LibreSprite/LibreSprite/blob/5f8c7ed908245d0663bb2715f1730d76273c032e/INSTALL.md#linux-dependencies) (add -y after `install`; remove `cmake` (see video for demo)):

```bash
sudo apt-get install cmake g++ libfreetype6-dev libgif-dev libgtest-dev libjpeg-dev libpixman-1-dev libpng-dev libsdl2-dev libsdl2-image-dev libtinyxml2-dev libnode-dev ninja-build zlib1g-dev libarchive-dev
```

---

```bash
sudo apt-get install -y ccache libssl-dev
```

---

[LibreSprite/INSTALL.md#compiling](https://github.com/LibreSprite/LibreSprite/blob/5f8c7ed908245d0663bb2715f1730d76273c032e/INSTALL.md#compiling):

```bash
cd LibreSprite
mkdir build
cd build
```

---

```bash
cmake .. -G Ninja -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_SCAN_FOR_MODULES=OFF
```

---

[LibreSprite/INSTALL.md#linux-details](https://github.com/LibreSprite/LibreSprite/blob/5f8c7ed908245d0663bb2715f1730d76273c032e/INSTALL.md#linux-details):

```bash
ninja libresprite
```

---

```bash
bin/libresprite --version
bin/libresprite
```

---

To Restart:

```bash
cd ../.. && rm -rf LibreSprite ~/.config/libresprite/
```

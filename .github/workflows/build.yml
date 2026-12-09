name: Build NoiseBrick
on: [push]
jobs:
  build:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - uses: actions/checkout@v4
        with:
          repository: libsdl-org/SDL-1.2
          path: SDL-1.2.15
      - uses: actions/checkout@v4
        with:
          repository: alsa-project/alsa-lib
          ref: v1.2.4
          path: alsa-lib
      - name: Build Static ALSA + Static SDL 1.2 & NoiseBrick (ARM Hard-Float)
        run: |
          set -e
          sudo apt-get update
          sudo apt-get install -y g++-arm-linux-gnueabihf gcc-arm-linux-gnueabihf make autoconf automake libtool

          SYSROOT="$(pwd)/sysroot"
          mkdir -p "$SYSROOT"

          # 1. Компилируем статическую alsa-lib (libasound.a)
          cd alsa-lib
          libtoolize --force --copy --automake
          aclocal
          autoheader
          automake --foreign --copy --add-missing
          autoconf
          CFLAGS="-O2 -march=armv7-a -mfpu=neon -mfloat-abi=hard" \
          ./configure --host=arm-linux-gnueabihf --prefix="$SYSROOT" \
            --enable-static --disable-shared --disable-python --disable-topology --disable-ucm
          make -j$(nproc)
          make install
          cd ..

          # 2. Компилируем статическую SDL 1.2 с жестко вшитой ALSA (--disable-alsa-shared)
          cd SDL-1.2.15
          ./autogen.sh
          CFLAGS="-O2 -march=armv7-a -mfpu=neon -mfloat-abi=hard -fcommon -I$SYSROOT/include" \
          LDFLAGS="-L$SYSROOT/lib" \
          ./configure --host=arm-linux-gnueabihf --prefix="$SYSROOT" \
            --disable-shared --enable-static \
            --disable-video-x11 --disable-video-opengl --disable-video-dummy \
            --enable-video-fbcon --enable-alsa --disable-alsa-shared \
            --with-alsa-prefix="$SYSROOT/lib" --with-alsa-inc-prefix="$SYSROOT/include" \
            --enable-joystick --disable-cdrom --disable-input-tslib
          make -j$(nproc)
          make install
          cd ..

          # 3. Собираем полностью автономный статический бинарник (-static)
          mkdir -p out/NoiseBrick
          arm-linux-gnueabihf-g++ -O3 -std=c++17 -march=armv7-a -mfpu=neon -mfloat-abi=hard \
            main.cpp -o out/NoiseBrick/NoiseBrick \
            -I"$SYSROOT/include" -L"$SYSROOT/lib" \
            -lSDL -lasound -lpthread -lm -ldl -static

          # 4. Копируем полные системные конфиги ALSA (alsa.conf, pcm/default.conf и др.) в папку приложения!
          cp -r "$SYSROOT/share/alsa" out/NoiseBrick/alsa_share

          # 5. Скрипт запуска: указываем ALSA_CONFIG_PATH на встроенный alsa.conf и AUDIODEV=hw:0,0
          cat << 'EOF' > out/NoiseBrick.sh
          #!/bin/sh
          progdir=$(dirname "$0")/NoiseBrick
          cd "$progdir"
          export SDL_VIDEODRIVER=fbcon
          export SDL_FBDEV=/dev/fb0
          export SDL_NOMOUSE=1
          export SDL_AUDIODRIVER=alsa
          export ALSA_CONFIG_DIR="$progdir/alsa_share"
          export ALSA_CONFIG_PATH="$progdir/alsa_share/alsa.conf"
          export AUDIODEV=plughw:0,0

          amixer sset Master unmute >/dev/null 2>&1
          amixer sset Master 85% >/dev/null 2>&1
          amixer sset Speaker unmute >/dev/null 2>&1
          amixer sset Speaker 85% >/dev/null 2>&1
          amixer sset PCM 85% >/dev/null 2>&1

          HOME="$progdir" ./NoiseBrick > "$progdir/log.txt" 2>&1
          EOF
          chmod +x out/NoiseBrick/NoiseBrick out/NoiseBrick.sh
      - name: Upload ready APPS package
        uses: actions/upload-artifact@v4
        with:
          name: NoiseBrick-GarlicOS-APPS
          path: out/

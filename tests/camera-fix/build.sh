B=/opt/android-ndk-r29/toolchains/llvm/prebuilt/linux-x86_64/bin; O="--target=armv7a-linux-androideabi30 -mthumb"
$B/clang $O -Os -fno-stack-protector -fomit-frame-pointer -c slot.c -o slot.o && $B/llvm-objcopy -O binary -j .text slot.o slot.bin && $B/clang $O -c caves.S -o caves.o && $B/llvm-objcopy -O binary -j .text caves.o caves.bin && python3 patch.py "$1" slot.bin caves.bin lib.so

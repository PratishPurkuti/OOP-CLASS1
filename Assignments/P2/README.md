# P2 — Image Tool

A C++17 command-line tool that loads PNG, JPEG, or BMP images, optionally converts them to grayscale, and saves the result. It validates and lists the other image operations in the order entered so they can be applied in P03. Use `--open` to open the saved file in the default viewer.

## Build

Run from this folder. CMake fetches FTXUI during configuration.

```sh
cmake -S . -B build
cmake --build build
```

With MSYS2, add `-G Ninja` to the configure command. In Windows PowerShell, use `.\build\imgtool.exe` in the examples.

## Five example commands

```sh
./build/imgtool images/Hulda.jpg gray.png -g
./build/imgtool images/Hulda.jpg converted.bmp
./build/imgtool images/Hulda.jpg ordered.jpg -b=-20 --grayscale -r 90 -b 5
./build/imgtool images/Hulda.jpg output.txt
./build/imgtool images/Hulda.jpg output.png --rotate 45
```

The fourth command rejects the output extension. The fifth rejects the rotation angle. Both print usage and exit with status 1.

[Course starter and assignment](https://github.com/rugbyprof/2143-Object-Oriented-Programming/tree/master/Assignments/P02)

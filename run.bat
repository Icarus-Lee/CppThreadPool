rm -Force -r build
cmake -B build .
cmake --build build
.\build\Debug\CppProject.exe
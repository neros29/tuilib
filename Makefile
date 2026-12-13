all:
	mkdir -p build
	cmake -B build -DPython_EXECUTABLE="$(realpath myenv/bin/python3)" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=clang++
	cmake --build build

release:
	mkdir -p build
	cmake -B build -DCMAKE_BUILD_TYPE=Release -DPython_EXECUTABLE="$(realpath myenv/bin/python3)" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
	cmake --build build

clean:
	rm -rf build/*
	rm -rf data/*

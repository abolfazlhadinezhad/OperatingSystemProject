.PHONY: build phase1 phase2 test stress clean docs
build:
	cmake --preset debug && cmake --build build --parallel
phase1: build
	./build/library_phase1 --scenario-dir scenarios/basic --log-file logs/phase1.log
phase2: build
	./build/library_phase2 --scenario-dir scenarios/basic --log-file logs/phase2.log
test: build
	ctest --test-dir build --output-on-failure
stress: build
	python3 tests/stress.py --build-dir build
clean:
	rm -rf build build-release build-asan build-tsan logs
docs:
	python3 scripts/generate_docs.py

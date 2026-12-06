CXX ?= clang++
CXXFLAGS ?= -std=c++20 -Wall -Wextra -Wpedantic -O2
INCLUDES = -Iengine/session/include
BUILD_DIR = build

.PHONY: all test test-cpp test-probes test-c1 bench clean

all: $(BUILD_DIR)/test_session_contract.exe $(BUILD_DIR)/libobs_probe.exe $(BUILD_DIR)/gstreamer_probe.exe

$(BUILD_DIR):
	@if not exist $(BUILD_DIR) mkdir $(BUILD_DIR)

$(BUILD_DIR)/test_session_contract.exe: engine/session/src/session_controller.cpp tests/contract/test_session_contract.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) engine/session/src/session_controller.cpp tests/contract/test_session_contract.cpp -o $(BUILD_DIR)/test_session_contract.exe

$(BUILD_DIR)/libobs_probe.exe: engine/session/src/session_controller.cpp backends/libobs_probe/main.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) engine/session/src/session_controller.cpp backends/libobs_probe/main.cpp -o $(BUILD_DIR)/libobs_probe.exe

$(BUILD_DIR)/gstreamer_probe.exe: engine/session/src/session_controller.cpp backends/gstreamer_probe/main.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) engine/session/src/session_controller.cpp backends/gstreamer_probe/main.cpp -o $(BUILD_DIR)/gstreamer_probe.exe

test-cpp: $(BUILD_DIR)/test_session_contract.exe
	./$(BUILD_DIR)/test_session_contract.exe

test-probes: $(BUILD_DIR)/libobs_probe.exe $(BUILD_DIR)/gstreamer_probe.exe
	./$(BUILD_DIR)/libobs_probe.exe
	./$(BUILD_DIR)/gstreamer_probe.exe

test-c1:
	python -m unittest discover -s tests/integration -p "test_*.py" -v

bench:
	python bench/run_m0_bench.py

test: test-cpp test-probes test-c1

clean:
	@if exist $(BUILD_DIR) rmdir /s /q $(BUILD_DIR)

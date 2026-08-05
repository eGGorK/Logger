CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -pthread -fPIC
INCLUDES := -Ilogger/include
BUILD    := build
LIB      := liblogger.so
APP      := logger_app
LIB_SRC  := logger/src/logger.cpp
APP_SRC  := app/main.cpp

.PHONY: all test clean

all: $(LIB) $(APP)

$(BUILD)/logger.o: $(LIB_SRC) logger/include/logger/logger.h logger/include/logger/thread_safe_queue.h
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(LIB): $(BUILD)/logger.o
	$(CXX) -shared -o $@ $^

$(BUILD)/app_main.o: $(APP_SRC) logger/include/logger/logger.h logger/include/logger/thread_safe_queue.h
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(APP): $(BUILD)/app_main.o $(LIB)
	$(CXX) $(CXXFLAGS) -o $@ $< -L. -llogger -Wl,-rpath,'$$ORIGIN'

test: $(APP)
	rm -f /tmp/opencode/app.log
	printf 'ERROR fail\nINFO ok\nDEBUG hidden\nexit\n' | ./$(APP) /tmp/opencode/app.log > /dev/null
	grep -Fq '[ERROR] fail'    /tmp/opencode/app.log
	grep -Fq '[INFO] ok'       /tmp/opencode/app.log
	! grep -Fq '[DEBUG] hidden' /tmp/opencode/app.log
	rm -f /tmp/opencode/app.log
	printf 'LEVEL DEBUG\nDEBUG now-visible\nexit\n' | ./$(APP) /tmp/opencode/app.log > /dev/null
	grep -Fq '[DEBUG] now-visible' /tmp/opencode/app.log
	rm -f /tmp/opencode/app.log
	printf 'ERROR fail\nLEVEL DEBUG\nplain-msg\nLEVEL INFO\ninfo-now\nexit\n' | ./$(APP) /tmp/opencode/app.log > /dev/null
	grep -Fq '[ERROR] fail'      /tmp/opencode/app.log
	grep -Fq '[DEBUG] plain-msg' /tmp/opencode/app.log
	grep -Fq '[INFO] info-now'   /tmp/opencode/app.log
	@echo "TESTS PASSED"

clean:
	rm -rf $(BUILD) $(LIB) $(APP)

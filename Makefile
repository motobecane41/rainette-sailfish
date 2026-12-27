rainette: main.cpp arcade.h arcade_pad.hpp arcade_ui.h
	$(CXX) $(CFLAGS) -std=c++14 -Wall main.cpp -o $@ -lSDL2 -lGLESv2 -lm
clean:
	rm -f rainette
test:
	$(CXX) -DTEST -std=c++14 main.cpp -o /tmp/rainette-test -lm
	/tmp/rainette-test

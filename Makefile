CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra
SRC = main.cpp OrderBook.cpp
OUT = order_book

all: $(OUT)

$(OUT): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(OUT)

clean:
	rm -f $(OUT) *.o
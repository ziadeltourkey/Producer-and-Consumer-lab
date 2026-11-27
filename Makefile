cxx      = g++
cxxflags = -std=c++11 -Wall -Wextra
ldlibs   = -pthread -lrt

all: producer consumer

producer: producer.cpp
	$(cxx) $(cxxflags) -o producer producer.cpp $(ldlibs)

consumer: consumer.cpp
	$(cxx) $(cxxflags) -o consumer consumer.cpp $(ldlibs)

clean:
	rm -f producer consumer

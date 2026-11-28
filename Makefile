
# "make" builds producer and consumer, "make clean" deletes them

cxx      = g++          # lelcmpiler welflags
cxxflags = -std=c++11 -Wall -Wextra      # c++11 wbtzher kl elt7zeerat
ldlibs   = -pthread -lrt     # librries: el -pthread 34an elsemaphores wel -lrt 34an elshred mmry felsystems el2dima

# default target: bybny el 2 prog
all: producer consumer

# bybny elprdcr mn el producer.cpp
producer: producer.cpp
	$(cxx) $(cxxflags) -o producer producer.cpp $(ldlibs)

# bybny elcnsmr mn el consumer.cpp
consumer: consumer.cpp
	$(cxx) $(cxxflags) -o consumer consumer.cpp $(ldlibs)

# hna b2a b dlet beh elprgrms elcmpiled
clean:
	rm -f producer consumer

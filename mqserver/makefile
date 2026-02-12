.PHONY: mq_exchange mq_queue clean

mq_exchange: mq_exchange.hpp
	g++ -std=c++11 -o $@ $^

mq_queue: mq_queue.hpp
	g++ -std=c++11 -o $@ $^

clean:
	rm -f mq_exchange mq_queue
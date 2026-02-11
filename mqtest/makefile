.PHONY: mq_exchangetest
mq_exchangetest:mq_exchangetest.cpp
	g++ -g -std=c++11 $^ -o $@ -lgtest -lprotobuf -lsqlite3
mq_filetest:mq_filetest.cpp
	g++ -g -std=c++11 $^ -o $@
clean:
	rm -rf mq_filetest mq_exchangetest
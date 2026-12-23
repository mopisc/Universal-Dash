CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic
ROOT := ../..
INCLUDES := -Istubs -I$(ROOT)/components/can_transport/include -I$(ROOT)/components/holley_protocol/include -I$(ROOT)/components/signals/include
SOURCES := test_decoder.c $(ROOT)/components/holley_protocol/holley_protocol.c $(ROOT)/components/signals/signals.c

.PHONY: test clean
test: decoder_tests
	./decoder_tests

decoder_tests: $(SOURCES)
	$(CC) $(CFLAGS) $(INCLUDES) $(SOURCES) -o $@

clean:
	rm -f decoder_tests

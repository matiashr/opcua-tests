
CPP_FILES := $(wildcard *.cpp)
CPP_OBJS := $(CPP_FILES:.cpp=.o)

C_FILES := $(wildcard *.c)
C_OBJS := $(C_FILES:.c=.o)

OBJS := $(C_OBJS) $(CPP_OBJS)

.PHONY: all clean what

all: app

%.o: %.c
	gcc -g -I. -std=c99 -c $< -o $@

%.o: %.cpp
	g++ -g -I. -c $< -o $@


app: $(OBJS)
	g++ -g $(OBJS) -lmbedtls -lmbedx509 -lmbedcrypto -o app

what:
	@echo $(C_OBJS) $(CPP_OBJS)
	@echo $(CPP_FILES) $(C_FILES)

clean:
	rm -f *.o app

TARGET = ZTZ2215APP

SRC    = $(wildcard  ./I2C/*.c ./UEFI/*.c  ./GPIO/*.c ./UART/*.c ./NET/*.c ./RECORD/*.c ./sriolib/*.c)
OBJ    = $(patsubst %.c,%.o,$(SRC))
CC     = gcc
#CC     = aarch64-linux-gnu-gcc

$(TARGET):$(OBJ) 
	ar crs ZTZ2215.a $(OBJ)
	$(CC)   ./main.c -o $@ ZTZ2215.a -lpthread -L./NET/libaio -laio  -D_FILE_OFFSET_BITS=64
	
# 閿熾澻鎷疾閿熷徾璁规嫹閿熻鍑ゆ嫹閿熾澻鎷烾敓龂ゆ嫹閿熾澻鎷烾敓龂ゆ嫹鍕熾敓锾�?# 閿熾澻鎷锋羡閿熾澻鎷烾敓鐫澻鎷�?h涔熾敓龉侾澻鎷烾敓龂ゆ嫹
DEP   	:= $(foreach f, $(OBJ), $(f).d)
DEP     := $(wildcard $(DEP))
# 閿熾澻鎷烾敓龂ゆ嫹閿熾澻鎷烾敓澾ョ》鎷烾敓龂ゆ嫹閿熾澻鎷烾敓龂ゆ嫹閿熾澻鎷�?ifneq ($(DEP),)
	include $(DEP)


%.o:%.c
	$(CC)   -Wp,-MD,$@.d -c $< -o $@  
	
	

.PHONY:clean 
clean:
	rm $(TARGET) $(OBJ) $(DEP) ./ZTZ2215.a ./$(TARGET) ./ZTZ2215APP -f


install:
	cp $(TARGET) /usr/bin/
	cp rw	/usr/bin
	cp AllIpSet.sh /usr/bin
	chmod +x /usr/bin/AllIpSet.sh
	chmod +x /usr/bin/rw



.PHONY:all

all:duplicate_run

codepatch:
	gcc -g -fPIC -shared codepatch.c -o codepatch.so

wrapped_workpath:
	gcc -g -fPIC -shared wrapped_workpath.c -o wrapped_workpath.so

duplicate_run : duplicate_common.o duplicate_init.o duplicate_save.o duplicate_event.o duplicate_chkp.o duplicate_run.o
	gcc -g -o test.elf duplicate_common.c duplicate_init.c duplicate_save.c duplicate_event.c duplicate_chkp.c duplicate_run.c duplicate_common.h 
	#gcc -g -o test.elf duplicate_common.o duplicate_init.o duplicate_save.o duplicate_event.o duplicate_run.o 
	#gcc -g -o test.elf duplicate_common.o duplicate_init.o duplicate_save.o duplicate_run.o 

duplicate_common.o: duplicate_common.c
	gcc -g duplicate_common.c -c duplicate_common.o

duplicate_init.o: duplicate_init.c
	gcc duplicate_init.c -c duplicate_init.o

duplicate_save.o: duplicate_save.c
	gcc duplicate_save.c -c duplicate_save.o

duplicate_event.o: duplicate_event.c
	gcc duplicate_event.c -c duplicate_event.o

duplicate_chkp.o: duplicate_chkp.c
	gcc duplicate_chkp.c -c duplicate_chkp.o

duplicate_run.o: duplicate_run.c
	gcc duplicate_run.c -c duplicate_run.o


clean:
	rm -rf *.o

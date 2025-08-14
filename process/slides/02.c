#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/wait.h>


int main(){

	pid_t pid;
	unsigned val =1;
	pid = fork();
	if(pid < 0)
		return -1;
	else if(pid!=0){
		val++;
		wait(NULL);

	}
	else
		val--;

	printf("Val = %u/",val);
	return 0;



}

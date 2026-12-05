#ifndef _SO_SLAVE_H_
#define _SO_SLAVE_H_

#include <semaphore.h>

char *readFilepath(int pipefd, char *oldFilepath, sem_t *semaphore, long *fileId);
int processFile(int pipefd, char *filepath, long fileId);
void sendSolution(int pipefd, char *solution, int size);

#endif

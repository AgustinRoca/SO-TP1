#define _GNU_SOURCE

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <semaphore.h>

#include "utils/commonDef.h"
#include "utils/utils.h"
#include "slave.h"

// minisat prints small CPU times in exponent notation (9.5e-05 s)
#define COMMAND_FORMAT "minisat %s | egrep \"Number of|CPU|SAT\" | egrep -o \"[0-9]+\\.?[0-9]*(e-?[0-9]+)?|(UN)?SAT\""

int main(int argc, char **argv) {
    if (argc < 3) {
        printError("Not enough arguments.");
        exit(ERROR_NOT_ENOUGH_ARGUMENTS);
    }

    char *readPipeName = argv[0];
    char *writePipeName = argv[1];
    char *semaphoreName = argv[2];

    // Tiene que estar en el mismo orden que en el Application!!!!
    int readPipefd = open(readPipeName, O_RDONLY | O_NONBLOCK);
    if (readPipefd == -1) {
        perror("Could not open named pipe: ");
        exit(ERROR_FIFO_OPEN_FAIL);
    }
    int writePipefd = open(writePipeName, O_WRONLY);
    if (writePipefd == -1) {
        perror("Could not open named pipe: ");
        close(readPipefd);
        exit(ERROR_FIFO_OPEN_FAIL);
    }
    sem_t *semaphore = sem_open(semaphoreName, O_RDWR);
    if (semaphore == SEM_FAILED) {
        perror("Could not open shared semaphore");
        close(readPipefd);
        close(writePipefd);
        exit(ERROR_SEMOPEN_FAIL);
    }

    long fileId;
    char *filepath = NULL;
    while ((filepath = readFilepath(readPipefd, filepath, semaphore, &fileId)) != NULL && fileId >= 0) {
        if (processFile(writePipefd, filepath, fileId) != ERROR_NO) {
            break;
        }
    }
    if (filepath != NULL) {
        free(filepath);
    }

    sem_close(semaphore);
    close(writePipefd);
    close(readPipefd);
    exit(ERROR_NO);
}

char *readFilepath(int pipefd, char *oldFilepath, sem_t *semaphore, long *fileId) {
    if (oldFilepath != NULL) {
        free(oldFilepath);
    }

    sem_wait(semaphore);
    char *data = readFromFile(pipefd);
    if (data == NULL)
        return NULL;
    char *separatorPointer = strchr(data, '\n');
    if (separatorPointer == NULL) {
        free(data);
        return NULL;
    }

    sscanf(separatorPointer + 1, "%ld\n", fileId);
    *separatorPointer = '\0';

    return data;
}

int processFile(int pipefd, char *filepath, long fileId) {
    // Sized from the format: a fixed-size buffer overflowed once the pattern grew
    int commandSize = snprintf(NULL, 0, COMMAND_FORMAT, filepath) + 1; // + \0
    char *command = malloc(commandSize);
    if (command == NULL)
        return ERROR_ALLOC_MEMORY;

    snprintf(command, commandSize, COMMAND_FORMAT, filepath);
    FILE *output = popen(command, "r");
    free(command);
    if (output == NULL)
        return ERROR_POPEN_FAIL;

    // If minisat fails (missing file, minisat not installed...) the result is sent as an error (isSat = -1)
    int vars = 0, clauses = 0, isSat = -1;
    float cpuTime = 0;
    char sat[6] = ""; // UNSAT + \0
    if (fscanf(output, "%d\n%d\n%f\n%5s\n", &vars, &clauses, &cpuTime, sat) == 4) {
        isSat = (strcmp(sat, "UNSAT") == 0) ? 0 : (strcmp(sat, "SAT") == 0) ? 1 : -1;
    }
    if (isSat == -1) {
        vars = clauses = 0;
        cpuTime = 0;
    }
    pclose(output);

    int size = snprintf(NULL, 0, "%d\n%d\n%.5f\n%d\n%ld\n", vars, clauses, cpuTime, isSat, fileId) + 1; // + \0
    char *solutionData = malloc(size);
    if (solutionData == NULL)
        return ERROR_ALLOC_MEMORY;

    snprintf(solutionData, size, "%d\n%d\n%.5f\n%d\n%ld\n", vars, clauses, cpuTime, isSat, fileId);
    sendSolution(pipefd, solutionData, size);
    free(solutionData);
    return ERROR_NO;
}

void sendSolution(int pipefd, char *solution, int size) {
    write(pipefd, solution, size);
}

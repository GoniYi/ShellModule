#include <fcntl.h>
#include <libgen.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include "./jobs.h"

//list for jobs that gets updated as more are added
job_list_t *jobList;

//job id
int jobID = 1;

/*
* error checking function that checks background and foreground processes.
* *argv - arguments to be used
* *cmd - commands
* returns the id of the process that errored
* checks for valid first arg as well as percent symbol
*/
int errorChecker(char *argv[], char *cmd) {
    int aJid;
    if (argv[1] == NULL) {
        fprintf(stderr, "%s: syntax error\n", cmd);
    } else if (argv[1][0] != '%') {
        fprintf(stderr, "%s: input does not start with %%\n", cmd);
    } else if ((aJid = atoi(argv[1] + 1))) {
        return aJid;
    } else {
        fprintf(stderr, "job not entered\n");
    }
    return 0;
}

/*
Checks if a command is a redirection
*command - a comand to be checked
returns a boolean that represents if the cmd was a redirection or not
*/

int isRedirect(char *command) {
    return (strcmp(command, "<") == 0 || strcmp(command, ">") == 0 || strcmp(command, ">>") == 0);
}


/**
 * Catches and responds to signals
 * 
*/
void respondToSignals(void (*sig)(int)) {
    sigset_t sig_1;
    sigset_t sig_2;
    sigfillset(&sig_2);

    sigprocmask(SIG_SETMASK, &sig_2, &sig_1);

    // Ignore SIGINT (CTRL-C)
    signal(SIGINT, sig);
    
    // Ignore SIGTSTP (CTRL-Z)
    signal(SIGTSTP, sig);
    
    // Ignore SIGTTOU
    signal(SIGTTOU, sig);

    sigprocmask(SIG_SETMASK, &sig_1, NULL);

}

/*
* Handles child processes and redirections
* *argv - arguments to be used
* *token - tokens to create commands
* bg - represents if process is background or foreground
*/
void childProcess(char *tokens[512], char *argv[512], int bg){
    int status;
    int aJid;
    pid_t childPid;

    // case for cmd being a background process
    if (strcmp(argv[0], "bg") == 0) {
        // error check
        if ((aJid = errorChecker(argv, argv[0]))) {
            if ((childPid = get_job_pid(jobList, aJid)) == -1) {
                fprintf(stderr, "job not found\n");
            } else {
                killpg(childPid, SIGCONT);
                update_job_pid(jobList, childPid, RUNNING);
            }
        }
        return;
    }
       // checks for if foreground is checked
    else if (strcmp(argv[0], "fg") == 0) {
        // error checking for child process id
        if ((aJid = errorChecker(argv, argv[0]))) {
            if ((childPid = get_job_pid(jobList, aJid)) == -1) {
                fprintf(stderr, "job not entered\n");
            } else {
                killpg(childPid, SIGCONT);
                update_job_pid(jobList, childPid, RUNNING);
                // terminal goes to the foregorund
                tcsetpgrp(0, childPid);
                if (waitpid(childPid, &status, WUNTRACED) < 0) {
                    perror("waitpid");
                }
                // removes the job after singal has been sent
                if (WIFEXITED(status)) {
                    remove_job_pid(jobList, childPid);
                } else if (WIFSTOPPED(status)) {
                    // if a foreground process is stopped, update status and print its status
                    // print its current condition
                    update_job_pid(jobList, childPid, STOPPED);
                    printf("[%d] (%d) suspended by signal %d\n", aJid,
                           childPid, WSTOPSIG(status));
                } else if (WIFSIGNALED(status)) {
                    // terminate process and remove it from the job list
                    printf("(%d) terminated by signal %d\n", childPid,
                           WTERMSIG(status));
                    remove_job_pid(jobList, childPid);
                }
                // return to terminal
                tcsetpgrp(0, getpgrp());
            }
        }
        return;
    } 
    // fork to for child processes
    childPid = fork();
    if (childPid < 0) {
        // error check
        perror("fork");
    } else if (childPid == 0) {
        // return to terminal
        setpgid(getpid(), getpid());

        // if not in the background, return to terminal
        if (!bg) {
            tcsetpgrp(0, getpid());
        }
        // set signal handlers back to default
        respondToSignals(SIG_DFL);

        //checking the amount of in and output tokens for the types of redirections
        int in = 0;
        int out = 0;
        for (int i = 0; tokens[i] != NULL; i++) {
            if (strcmp(tokens[i], ">") == 0) {
                out++;
                if (out >= 2) {
                    fprintf(stderr, "Too many outputs\n");
                }
                if (tokens[i + 1] == NULL) {
                    fprintf(stderr, "No output path\n");
                } else {
                    // the case for no errors; we can write to the next files
                    close(1);
                    int file =
                        open(tokens[i + 1], O_WRONLY | O_CREAT | O_TRUNC, 0666);
                    if (file < 0) {
                        // error check for open
                        perror("open");
                        // clean up job list
                        cleanup_job_list(jobList);
                        exit(1);
                    }
                }
            }
            else if (strcmp(tokens[i], ">>") == 0) {
                out++;
                if (out >= 2) {
                    fprintf(stderr, "Too many outputs\n");
                }
                if (tokens[i + 1] == NULL) {
                    fprintf(stderr, "Need output path\n");
                } else {
                    close(1);
                    int file = open(tokens[i + 1],
                                    O_WRONLY | O_CREAT | O_APPEND, 0666);
                    if (file < 0) {
                        perror("open");
                        // cleanup_job_list(jobList);
                        cleanup_job_list(jobList);
                        exit(1);
                    }
                }

            } 
            else if (strcmp(tokens[i], "<") == 0) {
                in++;
                if (in >= 2) {
                    fprintf(stderr, "Too many outputs\n");
                }
                if (tokens[i + 1] == NULL) {
                    fprintf(stderr, "Need input path\n");
                } else {
                    printf("check test 15");
                    close(0);
                    int file = open(tokens[i + 1], O_RDONLY);
                    if (file < 0) {
                        perror("open");
                        // clean up job list
                        cleanup_job_list(jobList);
                        exit(1);
                    }
                }
            }
        }
        if (isRedirect(tokens[0]) == 1) {
            execv(tokens[2], argv);

        } else {
            execv(tokens[0], argv);
        }
            perror("execv");
            // clean up job list
            cleanup_job_list(jobList);
            exit(1);
    }
    if (!bg) {
        // store information about the process for printing

        if (waitpid(childPid, &status, WUNTRACED) < 0) {
            perror("waitpid");
            return;
        }
        if (WIFSTOPPED(status)) {
            add_job(jobList, jobID, childPid, STOPPED, argv[0]);
            printf("[%d] (%d) suspended by signal %d\n", jobID, childPid,
                   WSTOPSIG(status));
            jobID++;
        } else if (WIFSIGNALED(status)) {
            printf("(%d) terminated by signal %d\n", childPid,
                   WTERMSIG(status));
            jobID++;
        }
        // return to terminal
        tcsetpgrp(0, getpgrp());
    } else {
        // update bg job list
        add_job(jobList, jobID, childPid, RUNNING, argv[0]);
        printf("[%d] (%d)\n", jobID, childPid);
        jobID++;
    }
}

/*Helper function for exit in my cmds function
 */
void exit_cmd() {
    cleanup_job_list(jobList);
    exit(0);
}

/*
* Performs the chdir command
* *arg1 - directory to enter
* *arg2 - argument that should not exist
*/
void cd(char *arg1, char *arg2){
    if (arg1 == NULL) {
        fprintf(stderr, "Please enter a correct path\n");
    } else if (arg2 != NULL) {
        fprintf(stderr, "Syntax error\n");
    } else {
        if (chdir(arg1) != 0) {
            perror("chdir");
        }
    }   
}

/*
* Performs the link command
* *arg1 - file to be linked from
* *arg2 - file to be linked to
* *arg3 - checking right amount of args
*/
void ln(char *arg1, char *arg2, char *arg3){
    if (arg1 == NULL || arg2 == NULL || arg3 != NULL) {
        fprintf(stderr, "Syntax error\n");
    } else {
        if (link(arg1, arg2) == -1) {
            perror("link");
        }
    }
}

/*
* Performs the unlink command
* *arg1 - filename to be removed
* *arg2 - checking right amount of args

*/
void rm(char *arg1, char *arg2){
    if (arg1 == NULL || arg2 != NULL) {
        fprintf(stderr, "Syntax error\n");
    } else {
        if (unlink(arg1) == -1) {
            perror("rm");
        }
    }
}

// /*
// * Handles handles redirections based on the type of token
// * *redirectData - redirection tokens to allow for redirection
// */
// void redirects(char *redirectData[4]) {
//     if (strncmp(redirectData[0], "<", 1) == 0) {
//         close(0);
//         if (open(redirectData[1], O_RDONLY) == -1) {
//             perror("Error opening file for input redirection");
//             exit(1);
//         }
//     } else if (strncmp(redirectData[0], ">", 1) == 0) {
//         close(1);
//         if (open(redirectData[1], O_WRONLY | O_CREAT | O_TRUNC, 0666) == -1) {
//             perror("Error opening file for output redirection");
//             exit(1);
//         }
//     } else if (strncmp(redirectData[0], ">>", 2) == 0) {
//         close(1);
//         if (open(redirectData[1], O_WRONLY | O_CREAT | O_APPEND, 0666) == -1) {
//             perror("Error opening file for append redirection");
//             exit(1);
//         }
//     }
// }
// MOVES TO PARSE
/*
* Handles all commands
* *argv - arguments to be used
* *token - tokens to create commands
* *redirectData - redirection tokens to allow for redirection
*/
void cmds(char *argv[512], char *tokens[512], int bg){
    if (strcmp(argv[0], "cd") == 0) {
        cd(argv[1], argv[2]);
    } else if (strcmp(argv[0], "ln") == 0) {
        ln(argv[1], argv[2], argv[3]);
    } else if (strcmp(argv[0], "rm") == 0) {
        rm(argv[1], argv[2]);
    } else if (strcmp(argv[0], "exit") == 0) {
        exit_cmd();
    } else if (strcmp(argv[0], "jobs") == 0) {
        jobs(jobList);
        return;
    } else {
        childProcess(tokens, argv, bg);
    }
}

/*
* Parses user input
* buffer - raw input
* *tokens - array of tokenized strings
* *argv - array of cleaned arguments
* *bg - background processes
*/
void parse(char buffer[1024], char *tokens[512], char *argv[512], int bg) {
    int argvIndex;
    int tokenIndex;
    char *token =
        strtok(buffer, " \t");  // gets the first token in the buffer
    if (token != NULL) {
        tokens[0] = token;
        char *cleanIndex = strrchr(token, '/');
        if (cleanIndex == NULL && (isRedirect(tokens[0]) == 0)) {
            argv[0] = tokens[0];
        } else {  
            // increments index to the character after the backslash
            argv[0] = ++cleanIndex;
            if (cleanIndex == NULL) {
                argv[0] = "";
            }
        }
    } 
    else
    {
        return;
    }

    if (isRedirect(tokens[0]) == 1) {
        int i = 0;  // token index
        int j = 0;  // argv index

        token = strtok(NULL, " \t");
        i++;                             
        tokens[i] = token;          
        token = strtok(NULL, " \t");  
        i++;                            
        char *tempVar = basename(token);
        argv[0] = tempVar;  
                         
        tokens[i] = token; 
        j++;                      
        argvIndex = j;
        tokenIndex = i;
    } else {
        argvIndex = 1;
        tokenIndex = 1;
    }
    if (isRedirect(tokens[0]) == 1) {
        tokenIndex = 3;
    }
    token = strtok(NULL, " \t");
    while (token != NULL) {
        if (strcmp(token, ">") == 0 || strcmp(token, "<") == 0 ||
            strcmp(token, ">>") == 0) {
            tokens[tokenIndex] = token;
            tokenIndex++;
            // Skip the file name after redirection token
            token = strtok(NULL, " \t");
            if (token != NULL) {
                tokens[tokenIndex] = token;
                tokenIndex++;
            } else {
                // Clean up job listt
                fprintf(stderr, "error \n");
                cleanup_job_list(jobList);
                exit(1);
            }
        } else {
            argv[argvIndex] = token;
            tokens[tokenIndex] = token;
            tokenIndex++;
            argvIndex++;
        }
        token = strtok(NULL, " \t");
    }
    if (strcmp(tokens[tokenIndex - 1], "&") == 0 && token == NULL) {
        // check if background process exists
        bg = 1;
        tokens[tokenIndex - bg] = NULL;
        argv[argvIndex - bg] = NULL;
    }
    argv[argvIndex] = NULL;
    cmds(argv, tokens, bg);
}

/*
* Reads and prints shell prompt
*/
void readShellPrompt(){
    #ifdef PROMPT
    if (printf("33sh> ") < 0) { 
        fprintf(stderr, "Error");
    }
    if (fflush(stdout) < 0) {
        fprintf(stderr, "Error");
    }
    #endif
}

/*

Jobs that have been terminated need to be reaped.
This reaping function will clean up and remove child procroesses that have been terminated, which will stop
them from becomeing zombie rpcoesses. The main purpose is so that system resources will be released, and the next
process will be taken care of efficiently. It will also make use of the status to update the job list.
-  */
void reap() {
    int status;
    pid_t pID;

    while ((pID =
                waitpid(-1, &status, WNOHANG | WUNTRACED | WCONTINUED)) > 0) {
        int jID;

        if (WIFEXITED(status)) {
            //uses the status to make print statements about how the child procress may have exited
            // if the child process exits normlly, we can take it off the job list and print its id and stutus

            jID = get_job_jid(jobList, pID);
            remove_job_pid(jobList, pID);
            printf("[%d] (%d) terminated with exit status %d\n", jID,
                   pID, WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            jID = get_job_jid(jobList, pID);
            remove_job_pid(jobList, pID);
            printf("[%d] (%d) terminated by signal %d\n", jID, pID,
                   WTERMSIG(status));}
        else if (WIFSTOPPED(status)) {
            update_job_pid(jobList, pID, status);
            jID = get_job_jid(jobList, pID);
            printf("[%d] (%d) suspended by signal %d\n", jID, pID,
                   WSTOPSIG(status));
        }
         else if (WIFCONTINUED(status)) {
            update_job_pid(jobList, pID, status);
            jID = get_job_jid(jobList, pID);
            printf("[%d] (%d) resumed\n", jID, pID);

        } 
    }
}

/*
* Function for running the shell
*/
int main() {
    /* TODO: everything! */

    size_t count = 1024;
    int bg = 0;
    char buffer[1024];
    char *tokens[512];
    char *argv[512];
    respondToSignals(SIG_IGN);
    readShellPrompt();
    jobList = init_job_list();
    while (read(0, buffer, count) > 0) {
        buffer[strcspn(buffer, "\n")] = '\0';
        memset(tokens, 0, 1024 * sizeof(char *));
        parse(buffer, tokens, argv, bg);
        reap();
        readShellPrompt();
        if (argv[0] == NULL){
            continue;
        }
    }
    cleanup_job_list(jobList);
    return 0;
}

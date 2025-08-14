```
 ____  _          _ _   ____
/ ___|| |__   ___| | | |___ \
\___ \| '_ \ / _ \ | |   __) |
 ___) | | | |  __/ | |  / __/
|____/|_| |_|\___|_|_| |_____|
```

My code is structed account for error checking, running built in commands, redirections, parsing, and reaping

My error checking function checks for arguments and the type of command. This functions checks for valid commands and
arguments. If there is an error it returns the job id and prints the type of error that occured.

The built in commands is mainly copied and pasted from shell 2. They did not receive many changes besides
more succinct error messages and more efficent error checking

Redirections are also taken from shell 1, but they are also now involed in the job list. Whenever a redirection errors 
or terminates the job list is updated, and the type of error is printed.

The main difference in my code for shell 1 and shell 2 lies in my parse function. I had initially used a list of
redirect tokens to tell when I needed to account for redirections however, that was not the most efficient way to 
accout for redirections. In shell 2, I changed this to be an int that accounts for background processes. This int
will allow me to know if there is background and perform necessary computations to it. One such update is the addition
of account for backslashes since they can effect commands. This was a bug that I encountered in shell 1. 
Overall, the concept of parse did not change much, but there were sections thaat could have been optimized/ updated.

Reaping is the process of cleaning up child processes that have been terminated. This will prevent "zombie" processes
that just use system resources. My reaping function takes into account statuses and singals while updating the job list.
It also uses the job id and the process id print messagaes that correspond to the status of the processes.

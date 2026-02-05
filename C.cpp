#include <iostream>
#include <stdlib.h>
#include <unistd.h>
#include <cstring>
#include <vector>
#include <sys/wait.h>

using namespace std;
void no_pipe(vector<char*>& args, char*& writable_line) {
        pid_t child_pid = fork();

        if (child_pid == 0){

            //The child fork

            //If no cd command then continue
            args.push_back(nullptr);
            if (execvp(args[0], args.data()) == -1) {
                cout << "RaghavShell Error" << endl;
            }

            free(writable_line);
            exit(EXIT_FAILURE);
        } else if (child_pid < 0) {
            cout << "Process fork failed !" << endl;
        } else {
            int status;
            waitpid(child_pid, &status, 0);
            if (WIFEXITED(status)) {
                //Exited normally
                int exit_code = WEXITSTATUS(status);
                if (exit_code != 0) cout << "Command failed with exit code " << exit_code << endl;
            } else if (WIFSIGNALED(status)) {
                //Terminated with signal code
                cout << "Child terminated with signal code " << WTERMSIG(status) << endl;
            }
        }
}

using namespace std;
void execute_piped(vector<char*>& left_args, vector<char*>& right_args, char*& writable_line) {
    int pipefd[2]; // pipefd[0] -> read file descriptor, pipefd[1] -> write file descriptor
    if (pipe(pipefd) == -1) {
        perror("Piping failed");
        return;
    }

    pid_t p1 = fork();
    if (p1 == 0) {
        // Child 1 (Writer): Connect STDOUT to pipe write-end
        dup2(pipefd[1], STDOUT_FILENO);
        close(pipefd[0]); // Close unused read-end
        close(pipefd[1]);

        left_args.push_back(nullptr); // execvp requirement
        if (execvp(left_args[0], left_args.data()) == -1) {
            cout << "RaghavShell Error" << endl;
        }

        free(writable_line);
        exit(EXIT_FAILURE);
    }

    pid_t p2 = fork();
    if (p2 == 0) {
        // Child 2 (Reader): Connect STDIN to pipe read-end
        dup2(pipefd[0], STDIN_FILENO);
        close(pipefd[0]);
        close(pipefd[1]); // Close unused write-end

        right_args.push_back(nullptr); // execvp requirement
        if (execvp(right_args[0], right_args.data()) == -1) {
            cout << "RaghavShell Error" << endl;
        }

        free(writable_line);
        exit(EXIT_FAILURE);
    }

    //close both ends so processes don't hang
    close(pipefd[0]);
    close(pipefd[1]);
    waitpid(p1, NULL, 0);
    waitpid(p2, NULL, 0);
}

using namespace std;
int main(int ac, char **av) {
    
    while (true) {
        cout << "$RaghavShell> : ";
        string line;
        if (!getline(cin, line))
        if (line.empty()) continue;
        

        vector<char*> args;
        char* writable_line = strdup(line.c_str());
        int i = 0;
        int pipe_index = -1;
        char* token = strtok(writable_line, " ");

        while (token != nullptr) {
            if (strcmp(token, "|") == 0) {
                if (pipe_index != -1) {
                    cout << "multiple pipes are not allowed" << endl;
                    pipe_index = INT64_MIN;
                    break;
                }
                pipe_index = i;
            }
            args.push_back(token);
            token = strtok(NULL, " ");
            ++i;
        }

        //Only once piping is allowed
        if (pipe_index < 0 && pipe_index != -1) {
            free(writable_line);
            break;
        }

        //If there is a system command like cd or exit command then it is performed for parent
        if (strcmp(args[0], "cd") == 0) {
            if (args.size() < 2) perror("At least one arguement required with cd\n");
            else {
                if (chdir(args[1]) != 0) {
                    perror("An error occured during switching directories\n");
                }
            }
            free(writable_line);
            continue;
        } else if (strcmp(args[0], "exit") == 0) {
            cout << "Thanks for using !" << endl;
            free(writable_line);
            break;
        }

        if (pipe_index == -1) no_pipe(args, writable_line);
        else {
            vector<char*> left_args;
            for (i = 0; i < pipe_index; ++i) {
                left_args.push_back(args[i]);
            }
            if (left_args.size() == 0) {
                cout << "Left arguements are empty" << endl;
                free(writable_line);
                continue;
            }
            vector<char*> right_args;
            for (i = pipe_index + 1; i < args.size(); ++i) {
                right_args.push_back(args[i]);
            }
            if (right_args.size() == 0) {
                cout << "Left arguements are empty" << endl;
                free(writable_line);
                continue;
            }
            execute_piped(left_args, right_args, writable_line);
        }

    }
    return EXIT_SUCCESS;
}

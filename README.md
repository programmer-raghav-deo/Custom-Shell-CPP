# Custom-Shell-C++

Linux Systems Shell (C++)

    Developed a custom command-line interpreter using POSIX system calls (fork, execvp, waitpid).

    Implemented Inter-Process Communication (IPC) via pipes, enabling command chaining (e.g., ls | wc -l) through manual manipulation of File Descriptor tables and dup2.

    Handled Process Lifecycle Management, ensuring robust execution and preventing zombie processes via synchronous process waiting.

    Managed manual memory allocation and deallocation to ensure a leak-free execution environment for long-running sessions.


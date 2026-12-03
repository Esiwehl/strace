# ft_strace

A reimplementation of the Linux strace utility in C, developed as part of the 42 UNIX curriculum.

# Overview

ft_strace is a userspace debugging tool that observes the system calls made by a process and the signals it receives.

The project uses the Linux ptrace interface to establish a tracing relationship between two processes:

*Tracer*: The parent process responsible for observing and controlling execution.
*Tracee*: The child process executing the requested program.

The goal is to understand how userspace programs interact with the Linux kernel and how debugging tools observe those interactions.

# Project status

*Work in progress — process initialization and synchronization.*
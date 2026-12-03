# ft_strace — TODO

## Phase 1 — Child initialization

- [ ] Validate command-line arguments
- [x] Create child using fork()
- [ ] Sync parent and child without sleep()
- [ ] Close unused file descriptors
- [ ] Execute target using execve()
- [ ] Handle execve() failure using _exit()
- [ ] Test valid and invalid executable paths

## Phase 2 — Parent initialization

- [x] Attach using PTRACE_SEIZE
- [x] Enable PTRACE_O_TRACESYSGOOD
- [x] Stop child using PTRACE_INTERRUPT
- [x] Confirm stop using waitpid()
- [x] Implement reusable waitpid retry function
- [ ] Release child from sync
- [ ] Handle initialization failures and cleanup

## Phase 3 — Tracing engine

- [-] Implement PTRACE_SYSCALL loop
- [-] Distinguish different waitpid statuses
- [ ] Retrieve registers using PTRACE_GETREGSET
- [ ] Distinguish syscall entry from exit
- [ ] Save syscall arguments at entry
- [ ] Retrieve return value at exit
- [ ] Handle repeated execve() calls

## Phase 4 — Syscall decoding

- [ ] Create x86-64 syscall table
- [ ] Map syscall numbers to names
- [ ] Decode syscall arguments
- [ ] Read tracee memory
- [ ] Decode strings and buffers
- [ ] Decode flags and constants
- [ ] Decode return values and errno
- [ ] Format output to stderr

## Phase 5 — Signal management

- [-] Distinguish real SIGTRAP from tracing events
- [ ] Retrieve signal information
- [ ] Forward genuine signals
- [ ] Handle SIGSTOP and SIGCONT
- [ ] Implement PTRACE_LISTEN group-stop handling
- [ ] Handle interrupted and restarted syscalls
- [ ] Report normal and signal-based termination

## Phase 6 — 32-bit compatibility

- [ ] Detect register layout
- [ ] Implement i386 register extraction
- [ ] Create i386 syscall table
- [ ] Handle 32-bit argument and pointer sizes
- [ ] Test 32-bit executables

## Phase 7 — Mandatory validation

- [ ] Complete Makefile
- [ ] Check all ptrace requests against subject
- [ ] Test resource cleanup and error handling
- [ ] Compare output against real strace
- [ ] Test in Linux VM
- [ ] Check all mandatory requirements

## Phase 8 — Bonuses ??

- [ ] Implement PATH resolution
- [ ] Implement -c syscall statistics
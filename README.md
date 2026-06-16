# Simple Linux Container PoC

A lightweight Linux container implementation in C++ that demonstrates the core principles behind containerization, such as namespaces and filesystem isolation.

## Features

- **Namespace Isolation:** Utilizes `clone()` with flags for UTS, PID, IPC, Mount, and Network namespaces.
- **Filesystem Isolation:** Implements `chroot` to create a jailed environment.
- **Automatic Dependency Resolution:** Automatically identifies and copies necessary shared libraries for binaries (like `bash` and `ls`) into the jail using `ldd`.
- **Proc Filesystem:** Mounts `/proc` within the container to enable process monitoring tools like `top` or `ps`.

## Prerequisites

- **Operating System:** Linux (Kernel support for namespaces required).
- **Privileges:** Root access is required to use `clone()`, `chroot()`, and `mount()`.
- **Tools:** `g++`, `make`, `ldd`, `cp`.

## How to Use

1. **Compile the project:**
   ```bash
   make
   ```

2. **Run the container:**
   ```bash
   sudo ./main
   ```

3. **Cleanup (Optional):**
   The application cleans up the jail directory automatically on exit. To remove the binary:
   ```bash
   make clean
   ```

## Work In Progress (WIP)

This project is currently a Proof of Concept and has several areas for improvement:

- [x] **Relative Paths:** Replaced hardcoded absolute paths with a relative `jail` directory.
- [x] **Cleanup Logic:** The application now automatically removes the jail directory upon exit.
- [x] **Build System:** Added a `Makefile` for easier builds.
- [ ] **Error Handling:** Robustness of system calls and file operations can be improved.
- [ ] **Resource Limiting:** Implementation of `cgroups` to limit CPU and memory usage.
- [ ] **Network Configuration:** Enhanced network isolation and virtual interface setup.

## Technical Details

The container works by:
1. Creating a directory structure for the "jail".
2. Copying specified binaries and their dependencies into the jail.
3. Using `clone()` to start a child process in new namespaces.
4. The child process then `chroot`s into the jail, mounts `/proc`, and executes a shell.

---
*Note: This is a learning project and should not be used in production environments.*

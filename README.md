# ngit

**A Git-inspired Version Control System implemented in C.**

`ngit` is a personal systems programming project that aims to recreate the core concepts behind Git while exploring low-level programming, file handling, hashing, compression, data structures, and persistent storage.

The project is built from scratch in C to understand how version control systems manage files, store objects, and track changes internally.

## Features

### Implemented

- Repository initialization.
- Blob object creation.
- Git-compatible SHA-1 object hashing.
- Object compression using zlib.
- Content-addressable object storage.
- Object storage using hash-based directory paths.
- Reading stored objects using `cat-file`.
- Custom hash map (`obj_map`) for efficient index-entry lookup.
- Index initialization and loading.
- File staging implementation in progress.

### Work in Progress

- Recursive directory staging (`add .`).
- Complete index management.
- Tree object creation.
- Commit object creation.
- Branch and reference management.
- Working tree status.
- Commit history.

## Technologies Used

| Technology | Purpose |
|---|---|
| C | Core implementation |
| OpenSSL | SHA-1 hashing |
| zlib | Object compression |
| POSIX APIs | File and directory operations |
| Custom Hash Map | Index-entry management |
| GCC | Compilation |

## Project Structure

```text
ngit/
├── .ngit/
│   ├── objects/
│   ├── refs/
│   └── index
│
├── main.c
├── index.c
├── index.h
├── object.c
├── object.h
├── compression.c
├── compression.h
├── hash.c
├── hash.h
├── obj_map.c
├── obj_map.h
└── README.md
```

*The structure above represents the intended/current development layout and may evolve.*

## Getting Started

### Prerequisites

Make sure you have the following installed:

- GCC
- OpenSSL development libraries
- zlib development libraries

On Ubuntu/Debian:

```bash
sudo apt update
sudo apt install build-essential libssl-dev zlib1g-dev
```

### Build

Compile the project:

```bash
gcc main.c index.c object.c compression.c obj_map.c hash.c -o ngit -lz -lcrypto
```

### Initialize a Repository

```bash
./ngit init
```

This creates the repository metadata directory and the initial object/reference directory structure.

### Hash a File

```bash
./ngit hash-object <filename>
```

### Store an Object

```bash
./ngit hash-object <filename> -w
```

### Read an Object

```bash
./ngit cat-file <object-hash> -p
```

*Commands reflect the intended CLI interface; availability depends on the current implementation.*

## How Object Storage Works

`ngit` uses a content-addressable storage model inspired by Git.

A file is represented as a blob object. Before hashing, the object is prefixed with a header containing its type and content size.

For example:

```text
blob <size>\0<file-content>
```

The resulting object is hashed using SHA-1.

The hash determines where the object is stored:

```text
.ngit/
└── objects/
    └── ab/
        └── cdef1234...
```

The first two characters of the hash form the directory name, while the remaining characters form the filename.

Objects are compressed using zlib before being written to storage.

This approach allows identical content to share the same object rather than storing duplicate copies.

## Index and Staging

The index is responsible for maintaining information about files selected for the next commit.

Each index entry contains:

- File mode
- Blob hash
- File path

A custom hash map (`obj_map`) is used to manage index entries, enabling efficient lookup and modification using file paths.

The index is currently being developed to support recursive staging and eventually tree-object construction.

## Learning Objectives

This project explores several systems programming concepts:

- File descriptors and POSIX file operations.
- File and directory traversal.
- Dynamic memory allocation and ownership.
- Hashing and content-addressable storage.
- Data compression and decompression.
- Hash maps and collision handling.
- File indexing and serialization.
- Low-level storage design.
- Version control internals.

## Development Roadmap

- [x] Repository initialization
- [x] Blob object creation
- [x] SHA-1 object hashing
- [x] Object compression
- [x] Object storage
- [x] Basic object reading
- [x] Custom hash map implementation
- [x] Initial index implementation
- [ ] Complete file staging
- [ ] Recursive directory staging
- [ ] Tree objects
- [ ] Commit objects
- [ ] Branch references
- [ ] Status command
- [ ] Commit history

## Project Status

`ngit` is an actively developed learning project. Its goal is to understand and implement the fundamental mechanisms of a version control system, rather than provide a production-ready replacement for Git.

## License

Add your preferred open-source license here.

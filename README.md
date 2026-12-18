# LibSea

Utility library for C.

![Lib Sea. A utility library to conquer the C](assets/banner-libsea.svg)

## Background

_LibSea_ or _libsea_ is a utility library for C, it comes with basic interfaces
and dynamic data structures to make easier to start and standardise projects.
This is mostly a personal project, but if you liked it, feel free to use it and
make suggestions.

# Prerequisites
- C23 (LibSea seeks to use modern C features)
- Unix systems (Windows support is not guaranteed)

## Modules

| Module | Status | Description |
| --- | --- | --- |
| [`alloc.h`](include/sea//alloc.h) | ongoing | Memory management interface |
| [`arena.h`](include/sea/arena.h) | ongoing | Arena style allocator |
| [`pool.h`](include/sea/pool.h) | ongoing | Pool style allocator |
| [`vec.h`](include/sea/vec.h) | planned | Dynamic growable array |

## How to install

_libsea_ is a header based library, so all you need is to:
1. Download the header file you need (and its dependencies if any); add it to your project
2. Create a `.c` file (or use an existing one) to implement the library
3. Add the following snippet to this newly created file:
```c
#define SEA_<LIB>_IMPL
#include "sea/<LIB>.h"
```
Replacing `<LIB>` with your desired module. This will implement the C code of
library. Also don't forget to include the file in your compilation build
4. Import the library as normal with `#include`.

## Contributing

Feel free to open an issue or submit a pull request. See
[CONTRIBUTING](CONTRIBUTING.md) for information about how to develop and
contribute to this project.

## License

This project is under the MIT License. See [LICENSE](LICENSE) for more.

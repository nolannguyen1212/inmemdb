# memkv-cpp

![ci](https://github.com/nolannguyen1212/memkv-cpp/actions/workflows/ci.yml/badge.svg)

An in-memory key-value store written in C++20.

## Build

```sh
make && ./build/plain/memkv
```

Sanitizers: `make SAN=asan` (address + undefined) or `make SAN=tsan`.

Test: `make test` (requires GoogleTest and pkg-config), or `make test SAN=asan`.

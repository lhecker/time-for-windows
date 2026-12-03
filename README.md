# time for Windows

A tiny `time`-like command for Windows.
It runs a command and prints wall, user, and kernel time to stderr:

```
> time cmd /c dir
...
------------------------
Executed in    123.456ms
   usr time     12.345ms
   sys time     23.456ms
```

## Building

Requires Visual Studio with the C++ desktop workload.

```bat
build.cmd             :: release build for the host architecture
build.cmd x64         :: release build for x64
build.cmd arm64       :: release build for ARM64
build.cmd x64 debug   :: debug build
```

The output is `time-<arch>.exe`.

## License

Public domain ([Unlicense](LICENSE)).
